#include "MainWindow.h"

#include "core/RouteCatalog.h"
#include "core/SessionController.h"
#include "graphics/FlightSceneWidget.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFile>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStyle>
#include <QStringList>
#include <QTextBoundaryFinder>
#include <QScrollBar>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

namespace {

QLabel *plainLabel(const QString &text = QString(), const QString &objectName = QString()) {
    auto *result = new QLabel(text);
    result->setTextFormat(Qt::PlainText);
    result->setWordWrap(true);
    result->setMinimumWidth(0);
    result->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    if (!objectName.isEmpty()) result->setObjectName(objectName);
    return result;
}

QPushButton *makeButton(const QString &text, const QString &objectName,
                        const QString &kind = QStringLiteral("secondary")) {
    auto *result = new QPushButton(text);
    result->setObjectName(objectName);
    result->setProperty("kind", kind);
    result->setAccessibleName(text);
    result->setFocusPolicy(Qt::StrongFocus);
    return result;
}

QFrame *card() {
    auto *result = new QFrame;
    result->setObjectName(QStringLiteral("contentCard"));
    result->setFrameShape(QFrame::NoFrame);
    result->setMinimumWidth(0);
    result->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    return result;
}

QString durationText(qint64 seconds) {
    const qint64 minutes = seconds / 60;
    if (minutes < 60) return QStringLiteral("%1 menit").arg(minutes);
    const qint64 hours = minutes / 60;
    const qint64 rest = minutes % 60;
    return rest == 0 ? QStringLiteral("%1 jam").arg(hours)
                     : QStringLiteral("%1 jam %2 menit").arg(hours).arg(rest);
}

QString routeCodes(const Flight::Route &route) {
    return QStringLiteral("%1  →  %2").arg(route.origin.iata, route.destination.iata);
}

QString routeCities(const Flight::Route &route) {
    return QStringLiteral("%1, %2  →  %3, %4")
        .arg(route.origin.city, route.origin.country,
             route.destination.city, route.destination.country);
}

QString distanceText(const Flight::Route &route) {
    return QStringLiteral("%1 km").arg(qRound(Flight::distanceKm(route)));
}

QString sessionStatusText(Flight::Status status) {
    switch (status) {
    case Flight::Status::Running: return QStringLiteral("SEDANG BERLANGSUNG");
    case Flight::Status::Paused: return QStringLiteral("DIJEDA");
    case Flight::Status::Completed: return QStringLiteral("SELESAI");
    case Flight::Status::Cancelled: return QStringLiteral("DIBATALKAN");
    }
    return QStringLiteral("STATUS TIDAK DIKETAHUI");
}

QString cleanResourceText(QString value) {
    value.replace(QLatin1Char('\r'), QLatin1Char(' '));
    value.replace(QLatin1Char('\n'), QLatin1Char(' '));
    value.replace(QLatin1Char('\t'), QLatin1Char(' '));
    return value.simplified();
}

QString wrappedActivity(const QString &value) {
    // Add display-only soft break opportunities without splitting emoji/graphemes.
    // The original activity remains unchanged in the controller and file.
    QString result;
    QTextBoundaryFinder boundaries(QTextBoundaryFinder::Grapheme, value);
    int previous = 0, run = 0;
    for (int end = boundaries.toNextBoundary(); end >= 0; end = boundaries.toNextBoundary()) {
        const QString cluster = value.mid(previous, end - previous);
        result += cluster;
        if (cluster.trimmed().isEmpty()) run = 0;
        else if (++run == 16) { result += QChar(0x200b); run = 0; }
        previous = end;
    }
    return result;
}

} // namespace

MainWindow::MainWindow(Flight::SessionController &controller,
                       const Flight::RouteCatalog &catalog,
                       QWidget *parent)
    : QMainWindow(parent), m_controller(controller), m_catalog(catalog) {
    setObjectName(QStringLiteral("mainWindow"));
    setWindowTitle(QStringLiteral("Flight Timer"));
    setMinimumSize(1024, 640);
    resize(1280, 720);
    createUi();

    connect(&m_controller, &Flight::SessionController::changed,
            this, &MainWindow::refreshFromController);
    connect(&m_controller, &Flight::SessionController::persistenceStatus,
            this, [this](const QString &message, bool success) {
                m_lastPersistenceSuccess = success;
                setStatus(message, success);
                updateSaveControls();
            });
    connect(&m_controller, &Flight::SessionController::appError,
            this, [this](const QString &message) {
                setStatus(message, false);
            });

    connect(m_scene, &FlightSceneWidget::sceneError, this,
            [this](const QString &message) {
                m_sceneErrorLabel->setText(QStringLiteral("Scene: %1").arg(message));
                setStatus(QStringLiteral("Scene tidak dapat dimuat. %1").arg(message), false);
            });
    connect(m_scene, &FlightSceneWidget::diagnosticsChanged, this,
            [this](const QString &text) {
                m_diagnosticsLabel->setText(text.isEmpty()
                    ? QStringLiteral("Informasi renderer belum tersedia.") : text);
                if (text.contains(QStringLiteral("scene error:"))) return;
                if (text.contains(QStringLiteral("Earth texture loaded; Assimp airplane GLB loaded")))
                    m_sceneErrorLabel->setText(QStringLiteral("Scene bumi dan pesawat siap."));
                else if (text.contains(QStringLiteral("Earth texture loaded")))
                    m_sceneErrorLabel->setText(QStringLiteral("Globe siap; model pesawat belum tersedia."));
            });

    connect(m_homeNavButton, &QPushButton::clicked, this, [this] { setPage(Page::Home); });
    connect(m_historyNavButton, &QPushButton::clicked, this, [this] { setPage(Page::History); });
    connect(m_settingsNavButton, &QPushButton::clicked, this, [this] { setPage(Page::Settings); });
    connect(m_creditsNavButton, &QPushButton::clicked, this, [this] {
        if (m_page != Page::Credits) m_pageBeforeCredits = m_page;
        setPage(Page::Credits);
    });
    connect(m_creditsBackButton, &QPushButton::clicked, this, [this] {
        setPage(m_pageBeforeCredits == Page::Credits ? Page::Home : m_pageBeforeCredits);
    });

    connect(m_homeNewButton, &QPushButton::clicked, this, &MainWindow::openRoutePicker);
    connect(m_homeNextButton, &QPushButton::clicked, this, &MainWindow::openRoutePicker);
    connect(m_homeResumeButton, &QPushButton::clicked, this, &MainWindow::togglePauseResume);
    connect(m_homePauseButton, &QPushButton::clicked, this, &MainWindow::togglePauseResume);
    connect(m_homeCancelButton, &QPushButton::clicked, this, &MainWindow::confirmCancelFlight);
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::startSelectedFlight);
    connect(m_retrySaveButton, &QPushButton::clicked, this, [this] {
        if (!m_controller.retrySave() && m_controller.hasUnsavedChanges())
            setStatus(QStringLiteral("Penyimpanan belum berhasil. Periksa akses folder data lalu coba lagi."), false);
    });

    connect(m_originCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                if (m_updatingRouteControls || index < 0) return;
                const QString origin = m_originCombo->itemData(index).toString();
                for (const auto &route : m_catalog.routes()) {
                    if (route.enabled && route.origin.iata == origin) {
                        m_selectedRouteId = route.id;
                        break;
                    }
                }
                syncRouteControls();
                refreshRoutePreview();
                refreshBoardingPass();
                refreshFromController();
            });
    connect(m_destinationCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                if (m_updatingRouteControls || index < 0) return;
                m_selectedRouteId = m_destinationCombo->itemData(index).toString();
                refreshRoutePreview();
                refreshBoardingPass();
                refreshFromController();
            });
    connect(m_activityInput, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_activityCount->setText(QStringLiteral("%1 / 120 karakter").arg(text.size()));
        refreshBoardingPass();
    });
    connect(m_demoCheck, &QCheckBox::toggled, this, [this] { refreshBoardingPass(); });

    connect(m_normalHistoryButton, &QPushButton::clicked, this, [this] {
        m_showDemoHistory = false;
        refreshHistory();
    });
    connect(m_demoHistoryButton, &QPushButton::clicked, this, [this] {
        m_showDemoHistory = true;
        refreshHistory();
    });
    connect(m_autoRotateCheck, &QCheckBox::toggled, this, &MainWindow::updatePreferences);
    connect(m_lightingCombo, &QComboBox::currentIndexChanged,
            this, &MainWindow::updatePreferences);

    connect(m_sceneResetButton, &QPushButton::clicked, m_scene, &FlightSceneWidget::resetCamera);
    connect(m_openDataFolderButton, &QPushButton::clicked, this, [this] {
        const QUrl url = QUrl::fromLocalFile(m_controller.dataDirectory());
        if (!QDesktopServices::openUrl(url))
            setStatus(QStringLiteral("Folder data tidak dapat dibuka oleh sistem."), false);
    });

    m_diagnosticsLabel->setText(m_scene->diagnostics());
    setStatus(QStringLiteral("Data lokal siap."), true);
    populateRoutePicker();
    loadCredits();
    setPage(Page::Home);
    refreshFromController();
}

MainWindow::~MainWindow() {
    // A renderer may report cleanup diagnostics while its child widgets are being destroyed.
    if (m_scene) disconnect(m_scene, nullptr, this, nullptr);
}

void MainWindow::createUi() {
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:#08151b; color:#e8f2f2; font-size:14px; }"
        "QFrame#sceneFrame, QFrame#sideFrame { background:#0d1d24; border:1px solid #20353c; border-radius:14px; }"
        "QFrame#contentCard { background:#11232b; border:1px solid #263c43; border-radius:10px; }"
        "QLabel#brand { color:#ecf8f7; font-size:20px; font-weight:700; letter-spacing:1px; }"
        "QLabel#brandAccent { color:#63dce4; }"
        "QLabel#pageTitle { color:#f1f7f6; font-size:23px; font-weight:650; }"
        "QLabel#pageSubtitle, QLabel#mutedText, QLabel#sceneError { color:#a5b9bd; }"
        "QLabel#homeTitle { color:#f1f7f6; font-size:28px; font-weight:650; }"
        "QLabel#homeEyebrow { color:#77dfe5; font-size:12px; font-weight:650; }"
        "QLabel#largeTimer { color:#f2fbfa; font-size:40px; font-weight:500; font-family:monospace; }"
        "QLabel#routeCodes { color:#d8f7f5; font-size:21px; font-weight:650; }"
        "QLabel#fieldLabel { color:#dce9e8; font-weight:550; }"
        "QLabel#applicationStatus[success=\"true\"] { color:#a9e6d1; }"
        "QLabel#applicationStatus[success=\"false\"] { color:#f0c98f; }"
        "QLabel#metricValue { color:#e7f5f2; font-size:18px; font-weight:650; }"
        "QPushButton { background:#142831; color:#e0eceb; border:1px solid #314951; border-radius:8px; padding:9px 12px; min-height:20px; }"
        "QPushButton:hover { background:#1b3540; border-color:#4e727a; }"
        "QPushButton:focus { border:2px solid #66dce3; }"
        "QPushButton:disabled { color:#75878b; background:#101d22; border-color:#26353a; }"
        "QPushButton[kind=\"primary\"] { color:#062126; background:#72e0e2; border-color:#72e0e2; font-weight:700; }"
        "QPushButton[kind=\"primary\"]:hover { background:#a1f1ed; }"
        "QPushButton[kind=\"primary\"]:disabled { color:#879b9e; background:#1b3036; border-color:#314951; }"
        "QPushButton[nav=\"true\"] { background:transparent; border-color:transparent; padding:8px 10px; }"
        "QPushButton[nav=\"true\"]:checked { color:#84e5e7; background:#122930; border-color:#27464e; }"
        "QLineEdit, QComboBox { background:#09171d; color:#ecf4f3; border:1px solid #354c53; border-radius:7px; padding:9px 10px; min-height:22px; selection-background-color:#26767a; }"
        "QLineEdit:focus, QComboBox:focus { border:2px solid #66dce3; }"
        "QComboBox QAbstractItemView { background:#10242b; color:#edf4f3; selection-background-color:#22515a; }"
        "QCheckBox { spacing:10px; color:#e1eceb; }"
        "QCheckBox::indicator { width:18px; height:18px; border:1px solid #587078; border-radius:4px; background:#0a171d; }"
        "QCheckBox::indicator:checked { background:#72e0e2; border-color:#72e0e2; }"
        "QProgressBar { color:#eaf6f4; background:#15282e; border:0; border-radius:4px; min-height:12px; text-align:center; }"
        "QProgressBar::chunk { background:#63dce4; border-radius:4px; }"
        "QScrollArea { border:0; background:transparent; }"
        "QScrollBar:vertical { background:#0b1a20; width:10px; margin:2px; }"
        "QScrollBar::handle:vertical { background:#3b5961; border-radius:4px; min-height:25px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }"
    ));

    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralContent"));
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(18, 12, 18, 12);
    root->setSpacing(12);

    auto *header = new QWidget(central);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(2, 0, 2, 0);
    headerLayout->setSpacing(8);
    auto *brand = plainLabel(QStringLiteral("FLIGHT TIMER"), QStringLiteral("brand"));
    brand->setWordWrap(false);
    brand->setMinimumWidth(140);
    brand->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    headerLayout->addWidget(brand);
    auto *brandDot = plainLabel(QStringLiteral("·"), QStringLiteral("brandAccent"));
    brandDot->setFixedWidth(18);
    headerLayout->addWidget(brandDot);
    m_demoStatus = plainLabel(QStringLiteral("Mode Demo"));
    m_demoStatus->setObjectName(QStringLiteral("demoStatus"));
    m_demoStatus->setWordWrap(false);
    m_demoStatus->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    m_demoStatus->setAccessibleName(QStringLiteral("Mode Demo aktif, tidak dihitung dalam statistik normal"));
    headerLayout->addWidget(m_demoStatus);
    headerLayout->addStretch(1);

    auto makeNav = [header](const QString &text, const QString &name) {
        auto *button = makeButton(text, name);
        button->setProperty("nav", true);
        button->setCheckable(true);
        header->style()->unpolish(button);
        header->style()->polish(button);
        return button;
    };
    m_homeNavButton = makeNav(QStringLiteral("Beranda"), QStringLiteral("navHomeButton"));
    m_historyNavButton = makeNav(QStringLiteral("Riwayat"), QStringLiteral("navHistoryButton"));
    m_settingsNavButton = makeNav(QStringLiteral("Pengaturan"), QStringLiteral("navSettingsButton"));
    m_creditsNavButton = makeNav(QStringLiteral("Credits"), QStringLiteral("navCreditsButton"));
    auto *exitButton = makeButton(QStringLiteral("Keluar"), QStringLiteral("exitButton"));
    headerLayout->addWidget(m_homeNavButton);
    headerLayout->addWidget(m_historyNavButton);
    headerLayout->addWidget(m_settingsNavButton);
    headerLayout->addWidget(m_creditsNavButton);
    headerLayout->addWidget(exitButton);
    connect(exitButton, &QPushButton::clicked, this, &QWidget::close);
    root->addWidget(header);

    auto *body = new QHBoxLayout;
    body->setSpacing(14);
    auto *sceneFrame = new QFrame(central);
    sceneFrame->setObjectName(QStringLiteral("sceneFrame"));
    auto *sceneLayout = new QVBoxLayout(sceneFrame);
    sceneLayout->setContentsMargins(10, 10, 10, 10);
    sceneLayout->setSpacing(8);
    m_scene = new FlightSceneWidget(sceneFrame);
    m_scene->setObjectName(QStringLiteral("flightScene"));
    m_scene->setMinimumSize(420, 390);
    sceneLayout->addWidget(m_scene, 1);
    auto *sceneFooter = new QHBoxLayout;
    m_sceneErrorLabel = plainLabel(QStringLiteral("Memuat scene lokal…"), QStringLiteral("sceneError"));
    m_sceneErrorLabel->setObjectName(QStringLiteral("sceneError"));
    m_sceneErrorLabel->setMinimumWidth(0);
    m_sceneErrorLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    sceneFooter->addWidget(m_sceneErrorLabel, 1);
    m_sceneResetButton = makeButton(QStringLiteral("Reset kamera"), QStringLiteral("resetCameraButton"));
    sceneFooter->addWidget(m_sceneResetButton);
    sceneLayout->addLayout(sceneFooter);
    body->addWidget(sceneFrame, 13);

    auto *sideFrame = new QFrame(central);
    sideFrame->setObjectName(QStringLiteral("sideFrame"));
    sideFrame->setMinimumWidth(360);
    sideFrame->setMaximumWidth(450);
    auto *sideLayout = new QVBoxLayout(sideFrame);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea(sideFrame);
    scroll->setObjectName(QStringLiteral("contentScrollArea"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_panelStack = new QStackedWidget;
    m_panelStack->setObjectName(QStringLiteral("contentPages"));
    m_panelStack->setMinimumWidth(0);
    m_panelStack->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    scroll->setWidget(m_panelStack);
    scroll->setMinimumWidth(0);
    scroll->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    sideLayout->addWidget(scroll);
    body->addWidget(sideFrame, 7);
    root->addLayout(body, 1);

    auto *statusBar = new QWidget(central);
    auto *statusLayout = new QHBoxLayout(statusBar);
    statusLayout->setContentsMargins(4, 0, 4, 0);
    m_statusLabel = plainLabel(QString(), QStringLiteral("applicationStatus"));
    m_statusLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    statusLayout->addWidget(m_statusLabel, 1);
    m_retrySaveButton = makeButton(QStringLiteral("Coba simpan lagi"), QStringLiteral("retrySaveButton"));
    statusLayout->addWidget(m_retrySaveButton);
    root->addWidget(statusBar);
    setCentralWidget(central);

    QVBoxLayout *content = nullptr;
    QWidget *homePage = createPage(QStringLiteral("Penerbangan"),
                                   QStringLiteral("Atur waktu fokus melalui perjalanan pilihanmu."), &content);
    m_homeEyebrow = plainLabel(QString(), QStringLiteral("homeStatus"));
    m_homeEyebrow->setObjectName(QStringLiteral("homeEyebrow"));
    content->addWidget(m_homeEyebrow);
    m_homeTitle = plainLabel(QString(), QStringLiteral("homeTitle"));
    m_homeTitle->setObjectName(QStringLiteral("homeTitle"));
    content->addWidget(m_homeTitle);
    m_homeDescription = plainLabel();
    m_homeDescription->setObjectName(QStringLiteral("homeDescription"));

    auto *homeRouteCard = card();
    auto *homeRouteLayout = new QVBoxLayout(homeRouteCard);
    homeRouteLayout->setContentsMargins(14, 12, 14, 12);
    homeRouteLayout->setSpacing(4);
    m_homeRoute = plainLabel(QString(), QStringLiteral("homeRoute"));
    m_homeRoute->setObjectName(QStringLiteral("routeCodes"));
    m_homeActivity = plainLabel(QString(), QStringLiteral("homeActivity"));
    m_homeActivity->setObjectName(QStringLiteral("mutedText"));
    homeRouteLayout->addWidget(m_homeRoute);
    m_homeReference = plainLabel(QString(), QStringLiteral("homeReferenceDuration"));
    homeRouteLayout->addWidget(m_homeReference);
    homeRouteLayout->addWidget(m_homeActivity);
    content->addWidget(homeRouteCard);

    m_homeTimer = plainLabel(QStringLiteral("00:00:00"), QStringLiteral("countdownTimer"));
    m_homeTimer->setObjectName(QStringLiteral("largeTimer"));
    m_homeTimer->setAlignment(Qt::AlignCenter);
    m_homeTimerCaption = plainLabel(QString(), QStringLiteral("timerCaption"));
    m_homeTimerCaption->setAlignment(Qt::AlignCenter);
    content->addWidget(m_homeTimer);
    content->addWidget(m_homeTimerCaption);
    m_homeProgress = new QProgressBar;
    m_homeProgress->setObjectName(QStringLiteral("flightProgress"));
    m_homeProgress->setRange(0, 1000);
    m_homeProgress->setTextVisible(false);
    content->addWidget(m_homeProgress);
    m_homeProgressText = plainLabel(QString(), QStringLiteral("progressDescription"));
    m_homeProgressText->setAlignment(Qt::AlignCenter);
    content->addWidget(m_homeProgressText);
    m_homeEta = plainLabel(QString(), QStringLiteral("estimatedArrival"));
    m_homeEta->setAlignment(Qt::AlignCenter);
    content->addWidget(m_homeEta);
    m_homePauseReason = plainLabel(QString(), QStringLiteral("pauseReason"));
    m_homePauseReason->setAlignment(Qt::AlignCenter);
    content->addWidget(m_homePauseReason);
    content->addWidget(m_homeDescription);

    m_homeNewButton = makeButton(QStringLiteral("Mulai perjalanan"), QStringLiteral("newFlightButton"), QStringLiteral("primary"));
    m_homeResumeButton = makeButton(QStringLiteral("Lanjutkan perjalanan"), QStringLiteral("resumeFlightButton"), QStringLiteral("primary"));
    m_homePauseButton = makeButton(QStringLiteral("Jeda perjalanan"), QStringLiteral("pauseFlightButton"), QStringLiteral("primary"));
    m_homeCancelButton = makeButton(QStringLiteral("Akhiri sesi"), QStringLiteral("cancelFlightButton"));
    m_homeNextButton = makeButton(QStringLiteral("Perjalanan berikutnya"), QStringLiteral("nextFlightButton"), QStringLiteral("primary"));
    content->addWidget(m_homeNewButton);
    // Session actions stay outside the scrolling content at the minimum window size.
    m_sessionActions = new QWidget(sideFrame);
    m_sessionActions->setObjectName(QStringLiteral("sessionActions"));
    auto *sessionActionsLayout = new QHBoxLayout(m_sessionActions);
    sessionActionsLayout->setContentsMargins(16, 8, 16, 12);
    sessionActionsLayout->setSpacing(8);
    sessionActionsLayout->addWidget(m_homeResumeButton, 1);
    sessionActionsLayout->addWidget(m_homePauseButton, 1);
    sessionActionsLayout->addWidget(m_homeCancelButton);
    sessionActionsLayout->addWidget(m_homeNextButton, 1);
    sideLayout->addWidget(m_sessionActions);
    m_homeStats = plainLabel(QString(), QStringLiteral("homeStatistics"));
    m_homeStats->setObjectName(QStringLiteral("mutedText"));
    content->addWidget(m_homeStats);
    content->addStretch(1);

    QWidget *routesPage = createPage(QStringLiteral("Pilih rute"),
                                     QStringLiteral("Tujuan mengikuti rute yang tersedia."), &content);
    auto *originLabel = plainLabel(QStringLiteral("Bandara asal"), QStringLiteral("fieldLabel"));
    m_originCombo = new QComboBox;
    m_originCombo->setObjectName(QStringLiteral("routeOrigin"));
    m_originCombo->setAccessibleName(QStringLiteral("Bandara asal"));
    originLabel->setBuddy(m_originCombo);
    content->addWidget(originLabel);
    content->addWidget(m_originCombo);
    auto *destinationLabel = plainLabel(QStringLiteral("Tujuan yang tersedia"), QStringLiteral("fieldLabel"));
    m_destinationCombo = new QComboBox;
    m_destinationCombo->setObjectName(QStringLiteral("routeDestination"));
    m_destinationCombo->setAccessibleName(QStringLiteral("Tujuan penerbangan"));
    destinationLabel->setBuddy(m_destinationCombo);
    content->addWidget(destinationLabel);
    content->addWidget(m_destinationCombo);

    auto *previewCard = card();
    auto *previewLayout = new QVBoxLayout(previewCard);
    previewLayout->setContentsMargins(14, 12, 14, 12);
    previewLayout->setSpacing(5);
    auto *previewHeading = plainLabel(QStringLiteral("Preview rute"), QStringLiteral("fieldLabel"));
    m_routePreview = plainLabel(QString(), QStringLiteral("routePreview"));
    previewLayout->addWidget(previewHeading);
    previewLayout->addWidget(m_routePreview);
    content->addWidget(previewCard);

    auto *activityLabel = plainLabel(QStringLiteral("Aktivitas (opsional)"), QStringLiteral("fieldLabel"));
    activityLabel->setObjectName(QStringLiteral("activityLabel"));
    m_activityInput = new QLineEdit;
    m_activityInput->setObjectName(QStringLiteral("activityInput"));
    m_activityInput->setAccessibleName(QStringLiteral("Aktivitas opsional, maksimal 120 karakter"));
    m_activityInput->setMaxLength(120);
    m_activityInput->setPlaceholderText(QStringLiteral("Apa yang ingin kamu selesaikan?"));
    activityLabel->setBuddy(m_activityInput);
    content->addWidget(activityLabel);
    content->addWidget(m_activityInput);
    m_activityCount = plainLabel(QStringLiteral("0 / 120 karakter"), QStringLiteral("activityCharacterCount"));
    content->addWidget(m_activityCount);
    m_demoCheck = new QCheckBox(QStringLiteral("Mode demo · 60 detik"));
    m_demoCheck->setObjectName(QStringLiteral("demoModeCheck"));
    m_demoCheck->setAccessibleName(QStringLiteral("Mode demo, durasi 60 detik, dikecualikan dari statistik normal"));
    content->addWidget(m_demoCheck);
    auto *demoHint = plainLabel(QStringLiteral("Sesi demo tidak dihitung dalam statistik normal."),
                                QStringLiteral("mutedText"));
    content->addWidget(demoHint);
    m_routeActions = new QWidget(sideFrame);
    auto *routeButtons = new QHBoxLayout(m_routeActions);
    routeButtons->setContentsMargins(16, 8, 16, 12);
    auto *routeBack = makeButton(QStringLiteral("Kembali"), QStringLiteral("routeBackButton"));
    auto *boardingButton = makeButton(QStringLiteral("Lihat boarding pass"), QStringLiteral("continueToBoardingButton"), QStringLiteral("primary"));
    routeButtons->addWidget(routeBack);
    routeButtons->addWidget(boardingButton, 1);
    sideLayout->addWidget(m_routeActions);
    content->addStretch(1);
    connect(routeBack, &QPushButton::clicked, this, [this] { setPage(Page::Home); });
    connect(boardingButton, &QPushButton::clicked, this, [this] {
        const auto snapshot = m_controller.session();
        if (hasLiveSession(snapshot)) {
            setStatus(QStringLiteral("Lanjutkan atau akhiri perjalanan yang sedang aktif sebelum memilih rute lain."), false);
            setPage(Page::Home);
            return;
        }
        refreshBoardingPass();
        setPage(Page::BoardingPass);
    });

    QWidget *boardingPage = createPage(QStringLiteral("Boarding pass"),
                                       QStringLiteral("Periksa detail sebelum memulai sesi."), &content);
    auto *boardingCard = card();
    auto *boardingLayout = new QVBoxLayout(boardingCard);
    boardingLayout->setContentsMargins(16, 16, 16, 16);
    boardingLayout->setSpacing(8);
    m_boardingSummary = plainLabel(QString(), QStringLiteral("boardingRouteSummary"));
    m_boardingSummary->setObjectName(QStringLiteral("routeCodes"));
    m_boardingDuration = plainLabel(QString(), QStringLiteral("boardingDuration"));
    m_boardingReference = plainLabel(QString(), QStringLiteral("boardingReference"));
    m_boardingReference->setObjectName(QStringLiteral("mutedText"));
    boardingLayout->addWidget(m_boardingSummary);
    boardingLayout->addWidget(m_boardingDuration);
    boardingLayout->addWidget(m_boardingReference);
    content->addWidget(boardingCard);
    auto *boardingActivity = plainLabel(QString(), QStringLiteral("boardingActivity"));
    content->addWidget(boardingActivity);
    // Reuse the summary label for the activity in its own plainly rendered field.
    m_boardingActivityLabel = boardingActivity;
    m_boardingActions = new QWidget(sideFrame);
    auto *boardingButtons = new QHBoxLayout(m_boardingActions);
    boardingButtons->setContentsMargins(16, 8, 16, 12);
    auto *boardingBack = makeButton(QStringLiteral("Ubah rute"), QStringLiteral("boardingBackButton"));
    m_startButton = makeButton(QStringLiteral("Mulai penerbangan"), QStringLiteral("startFlightButton"), QStringLiteral("primary"));
    boardingButtons->addWidget(boardingBack);
    boardingButtons->addWidget(m_startButton, 1);
    sideLayout->addWidget(m_boardingActions);
    content->addStretch(1);
    connect(boardingBack, &QPushButton::clicked, this, [this] { setPage(Page::Routes); });

    QWidget *historyPage = createPage(QStringLiteral("Riwayat dan statistik"),
                                      QStringLiteral("Penerbangan demo dipisahkan dari statistik normal."), &content);
    auto *metrics = new QGridLayout;
    metrics->setHorizontalSpacing(8);
    metrics->setVerticalSpacing(8);
    auto addMetric = [metrics](const QString &title, const QString &name, QLabel **value, int row, int column) {
        auto *metricCard = card();
        auto *layout = new QVBoxLayout(metricCard);
        layout->setContentsMargins(10, 9, 10, 9);
        layout->setSpacing(4);
        auto *label = plainLabel(title, QStringLiteral("mutedText"));
        *value = plainLabel(QStringLiteral("—"), name);
        (*value)->setObjectName(QStringLiteral("metricValue"));
        layout->addWidget(label);
        layout->addWidget(*value);
        metrics->addWidget(metricCard, row, column);
    };
    addMetric(QStringLiteral("Total waktu fokus"), QStringLiteral("statFocus"), &m_statFocus, 0, 0);
    addMetric(QStringLiteral("Penerbangan selesai"), QStringLiteral("statCompleted"), &m_statCompleted, 0, 1);
    addMetric(QStringLiteral("Kota dikunjungi"), QStringLiteral("statCities"), &m_statCities, 1, 0);
    addMetric(QStringLiteral("Jarak terkumpul"), QStringLiteral("statDistance"), &m_statDistance, 1, 1);
    content->addLayout(metrics);
    auto *historyFilters = new QHBoxLayout;
    m_normalHistoryButton = makeButton(QStringLiteral("Normal"), QStringLiteral("historyNormalButton"));
    m_demoHistoryButton = makeButton(QStringLiteral("Mode demo"), QStringLiteral("historyDemoButton"));
    m_normalHistoryButton->setCheckable(true);
    m_demoHistoryButton->setCheckable(true);
    historyFilters->addWidget(m_normalHistoryButton);
    historyFilters->addWidget(m_demoHistoryButton);
    content->addLayout(historyFilters);
    m_historyRows = new QWidget;
    m_historyRows->setObjectName(QStringLiteral("historyRows"));
    m_historyRowsLayout = new QVBoxLayout(m_historyRows);
    m_historyRowsLayout->setContentsMargins(0, 0, 0, 0);
    m_historyRowsLayout->setSpacing(8);
    content->addWidget(m_historyRows);
    content->addStretch(1);

    QWidget *settingsPage = createPage(QStringLiteral("Pengaturan"),
                                       QStringLiteral("Atur tampilan scene dan periksa lokasi data lokal."), &content);
    m_autoRotateCheck = new QCheckBox(QStringLiteral("Rotasi globe otomatis"));
    m_autoRotateCheck->setObjectName(QStringLiteral("autoRotateCheck"));
    m_autoRotateCheck->setAccessibleName(QStringLiteral("Rotasi globe otomatis"));
    content->addWidget(m_autoRotateCheck);
    auto *lightingLabel = plainLabel(QStringLiteral("Pencahayaan"), QStringLiteral("fieldLabel"));
    m_lightingCombo = new QComboBox;
    m_lightingCombo->setObjectName(QStringLiteral("lightingModeCombo"));
    m_lightingCombo->setAccessibleName(QStringLiteral("Mode pencahayaan scene"));
    m_lightingCombo->addItem(QStringLiteral("Malam"), QStringLiteral("night"));
    m_lightingCombo->addItem(QStringLiteral("Siang"), QStringLiteral("day"));
    lightingLabel->setBuddy(m_lightingCombo);
    content->addWidget(lightingLabel);
    content->addWidget(m_lightingCombo);
    m_sceneResetButton->setText(QStringLiteral("Reset kamera"));
    auto *settingsReset = makeButton(QStringLiteral("Reset kamera"), QStringLiteral("settingsResetCameraButton"));
    connect(settingsReset, &QPushButton::clicked, m_scene, &FlightSceneWidget::resetCamera);
    content->addWidget(settingsReset);
    auto *folderHeading = plainLabel(QStringLiteral("Folder data"), QStringLiteral("fieldLabel"));
    content->addWidget(folderHeading);
    m_dataDirectoryLabel = plainLabel(m_controller.dataDirectory(), QStringLiteral("dataDirectory"));
    m_dataDirectoryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    content->addWidget(m_dataDirectoryLabel);
    m_openDataFolderButton = makeButton(QStringLiteral("Buka folder data"), QStringLiteral("openDataFolderButton"));
    content->addWidget(m_openDataFolderButton);
    content->addWidget(plainLabel(QStringLiteral("Diagnostik renderer"), QStringLiteral("fieldLabel")));
    m_diagnosticsLabel = plainLabel(QStringLiteral("Informasi renderer belum tersedia."), QStringLiteral("rendererDiagnostics"));
    m_diagnosticsLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    content->addWidget(m_diagnosticsLabel);
    content->addStretch(1);

    QWidget *creditsPage = createPage(QStringLiteral("Credits"),
                                      QStringLiteral("Tim pengembang Flight Timer."), &content);
    m_creditsText = plainLabel(QString(), QStringLiteral("creditsContent"));
    m_creditsText->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_creditsText->setMinimumHeight(220);
    content->addWidget(m_creditsText);
    m_creditsBackButton = makeButton(QStringLiteral("Kembali"), QStringLiteral("creditsBackButton"));
    content->addWidget(m_creditsBackButton);
    content->addStretch(1);

    Q_UNUSED(homePage);
    Q_UNUSED(routesPage);
    Q_UNUSED(boardingPage);
    Q_UNUSED(historyPage);
    Q_UNUSED(settingsPage);
    Q_UNUSED(creditsPage);
}

QWidget *MainWindow::createPage(const QString &title, const QString &subtitle,
                                QVBoxLayout **contentLayout) {
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("page_%1").arg(m_panelStack->count()));
    page->setMinimumWidth(0);
    page->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 18, 20, 20);
    layout->setSpacing(11);
    auto *heading = plainLabel(title, QStringLiteral("pageTitle"));
    heading->setObjectName(QStringLiteral("pageTitle"));
    auto *description = plainLabel(subtitle, QStringLiteral("pageSubtitle"));
    description->setObjectName(QStringLiteral("pageSubtitle"));
    layout->addWidget(heading);
    layout->addWidget(description);
    m_panelStack->addWidget(page);
    if (contentLayout) *contentLayout = layout;
    return page;
}

void MainWindow::setPage(Page page) {
    m_page = page;
    m_panelStack->setCurrentIndex(static_cast<int>(page));
    if (auto *scroll = findChild<QScrollArea *>(QStringLiteral("contentScrollArea")))
        scroll->verticalScrollBar()->setValue(0);
    updateNavigation();
    refreshFromController();
}

void MainWindow::updateNavigation() {
    const bool homeSelected = m_page == Page::Home || m_page == Page::Routes || m_page == Page::BoardingPass;
    m_homeNavButton->setChecked(homeSelected);
    m_historyNavButton->setChecked(m_page == Page::History);
    m_settingsNavButton->setChecked(m_page == Page::Settings);
    m_creditsNavButton->setChecked(m_page == Page::Credits);
}

void MainWindow::refreshFromController() {
    // Take one controller snapshot and use it for the home panel and renderer together.
    refresh(m_controller.session());
}

void MainWindow::refresh(const std::optional<Flight::Session> &snapshot) {
    m_displayedSession = snapshot;
    m_demoStatus->setVisible(snapshot && snapshot->demo
        && (hasLiveSession(snapshot) || (snapshot->status == Flight::Status::Completed && !m_showReadyAfterFinal)));
    m_routeActions->setVisible(m_page == Page::Routes);
    m_boardingActions->setVisible(m_page == Page::BoardingPass);
    refreshScene(snapshot);
    refreshHome(snapshot);
    refreshRoutePreview();
    refreshBoardingPass();
    syncSettings();
    refreshHistory();
    updateSaveControls();
}

void MainWindow::refreshScene(const std::optional<Flight::Session> &snapshot) {
    const Flight::Route *route = selectedRoute();
    double progress = 0.0;
    const bool live = hasLiveSession(snapshot);
    const bool displaySessionRoute = snapshot && (live || !m_showReadyAfterFinal);
    if (displaySessionRoute) {
        route = &snapshot->route;
        progress = snapshot->targetMs > 0
            ? std::clamp(double(snapshot->activeMs) / double(snapshot->targetMs), 0.0, 1.0)
            : 0.0;
    }
    if (!route) return;
    const auto &preferences = m_controller.state().preferences;
    m_scene->setFlight(*route, progress, preferences.lightingMode == QStringLiteral("night"),
                       preferences.autoRotate);
}

void MainWindow::refreshHome(const std::optional<Flight::Session> &snapshot) {
    const bool live = hasLiveSession(snapshot);
    const bool landed = snapshot && snapshot->status == Flight::Status::Completed && !m_showReadyAfterFinal;
    m_sessionActions->setVisible(live || (landed && m_page == Page::Home));
    const Flight::Route *route = (snapshot && (live || landed)) ? &snapshot->route : selectedRoute();
    if (route) {
        m_homeRoute->setText(routeCodes(*route) + QLatin1Char('\n') + routeCities(*route));
        m_homeReference->setText(QStringLiteral("Durasi referensi: %1").arg(Flight::formatTime(route->durationSeconds * 1000)));
    }

    m_homeNewButton->hide();
    m_homeResumeButton->hide();
    m_homePauseButton->hide();
    m_homeCancelButton->hide();
    m_homeNextButton->hide();
    m_homeTimer->setVisible(live || landed);
    m_homeTimerCaption->setVisible(live || landed);
    m_homeProgress->setVisible(live || landed);
    m_homeProgressText->setVisible(live || landed);
    m_homeEta->hide();
    m_homePauseReason->hide();
    m_homeActivity->hide();

    if (live && snapshot) {
        const qint64 remaining = std::max(qint64(0), snapshot->targetMs - snapshot->activeMs);
        const double progress = snapshot->targetMs > 0
            ? std::clamp(double(snapshot->activeMs) / double(snapshot->targetMs), 0.0, 1.0)
            : 0.0;
        const bool running = snapshot->status == Flight::Status::Running;
        m_homeEyebrow->setText(snapshot->demo
            ? QStringLiteral("MODE DEMO · %1").arg(sessionStatusText(snapshot->status))
            : sessionStatusText(snapshot->status));
        m_homeTitle->setText(running ? QStringLiteral("Waktunya fokus.") : QStringLiteral("Perjalanan dijeda."));
        m_homeDescription->setText(snapshot->activity.isEmpty()
            ? QStringLiteral("Satu perjalanan. Satu hal yang berarti.")
            : QStringLiteral("Aktivitas: %1").arg(wrappedActivity(snapshot->activity)));
        m_homeDescription->setToolTip(snapshot->activity);
        m_homeTimer->setText(Flight::formatTime(remaining));
        m_homeTimerCaption->setText(running ? QStringLiteral("WAKTU FOKUS TERSISA")
                                            : QStringLiteral("WAKTU TERSISA · DIJEDA"));
        m_homeProgress->setValue(qRound(progress * 1000.0));
        m_homeProgressText->setText(QStringLiteral("%1% perjalanan · %2 jarak rute")
            .arg(qRound(progress * 100.0)).arg(distanceText(snapshot->route)));
        if (running) {
            m_homeEta->setText(QStringLiteral("Estimasi tiba %1 · waktu lokal")
                .arg(QDateTime::currentDateTime().addMSecs(remaining).toString(QStringLiteral("HH:mm"))));
            m_homeEta->show();
            m_homePauseButton->show();
        } else {
            if (!snapshot->pauseReason.isEmpty()) {
                m_homePauseReason->setText(snapshot->pauseReason);
                m_homePauseReason->show();
            }
            m_homeResumeButton->show();
            m_homeResumeButton->setEnabled(!m_controller.hasUnsavedChanges());
        }
        m_homeCancelButton->show();
    } else if (landed && snapshot) {
        m_homeEyebrow->setText(m_controller.hasUnsavedChanges()
            ? QStringLiteral("PENDARATAN · BELUM TERSIMPAN") : QStringLiteral("PENDARATAN SELESAI"));
        m_homeTitle->setText(QStringLiteral("Tiba di tujuan."));
        m_homeDescription->setText(m_controller.hasUnsavedChanges()
            ? QStringLiteral("Durasi tercapai. Hasil belum tersimpan; coba simpan lagi.")
            : QStringLiteral("Penerbangan selesai. Waktu fokusmu tersimpan."));
        m_homeDescription->setToolTip(QString());
        if (snapshot->demo || !snapshot->activity.isEmpty()) {
            m_homeActivity->setText((snapshot->demo ? QStringLiteral("Mode demo · tidak masuk statistik normal\n") : QString())
                + (snapshot->activity.isEmpty() ? QString() : QStringLiteral("Aktivitas: %1").arg(wrappedActivity(snapshot->activity))));
            m_homeActivity->setToolTip(snapshot->activity);
            m_homeActivity->show();
        }
        m_homeTimer->setText(QStringLiteral("00:00:00"));
        m_homeTimerCaption->setText(m_controller.hasUnsavedChanges()
            ? QStringLiteral("BELUM TERSIMPAN · COBA SIMPAN LAGI") : QStringLiteral("WAKTU FOKUS TERCAPAI"));
        m_homeProgress->setValue(1000);
        m_homeProgressText->setText(QStringLiteral("100% perjalanan · %1 · Fokus %2")
            .arg(distanceText(snapshot->route), Flight::formatTime(snapshot->activeMs)));
        m_homeNextButton->show();
    } else {
        m_homeEyebrow->setText(QStringLiteral("SIAP BERANGKAT"));
        m_homeTitle->setText(QStringLiteral("Pilih perjalanan fokusmu."));
        m_homeDescription->setText(QStringLiteral("Pilih rute, lihat durasinya, lalu mulai saat siap."));
        m_homeNewButton->show();
        m_homeNewButton->setEnabled(!m_controller.hasUnsavedChanges());
    }

    const auto stats = m_controller.stats();
    m_homeStats->setText(QStringLiteral("Fokus %1  ·  %2 penerbangan selesai  ·  %3 kota  ·  %4 km")
        .arg(Flight::formatTime(stats.focusMs)).arg(stats.completed).arg(stats.cities)
        .arg(qRound(stats.distanceKm)));
}

void MainWindow::refreshRoutePreview() {
    const auto *route = selectedRoute();
    if (!route) {
        m_routePreview->setText(QStringLiteral("Tidak ada rute yang tersedia."));
        return;
    }
    m_routePreview->setText(QStringLiteral("%1\n%2\nDurasi penerbangan referensi: %3\nJarak rute: %4")
        .arg(routeCodes(*route), routeCities(*route), durationText(route->durationSeconds), distanceText(*route)));
}

void MainWindow::refreshBoardingPass() {
    if (!m_boardingSummary) return;
    const auto *route = selectedRoute();
    if (!route) {
        m_boardingSummary->setText(QStringLiteral("Rute tidak tersedia."));
        return;
    }
    const bool demo = m_demoCheck && m_demoCheck->isChecked();
    m_boardingSummary->setText(QStringLiteral("%1\n%2\nJarak rute: %3")
        .arg(routeCodes(*route), routeCities(*route), distanceText(*route)));
    m_boardingDuration->setText(QStringLiteral("Durasi sesi: %1")
        .arg(demo ? QStringLiteral("60 detik · Mode Demo") : durationText(route->durationSeconds)));
    m_boardingActivityLabel->setText(QStringLiteral("Aktivitas: %1")
        .arg(m_activityInput->text().trimmed().isEmpty()
            ? QStringLiteral("Waktu untuk fokus") : wrappedActivity(m_activityInput->text().trimmed())));
    m_boardingActivityLabel->setToolTip(m_activityInput->text().trimmed());
    m_boardingReference->setText(QStringLiteral("Durasi penerbangan referensi: %1. Durasi operasional dapat berbeda.\n%2")
        .arg(durationText(route->durationSeconds), route->durationBasis));
    m_startButton->setEnabled(!m_controller.hasUnsavedChanges());
}

void MainWindow::refreshHistory() {
    if (m_statFocus) {
        const auto stats = m_controller.stats();
        m_statFocus->setText(Flight::formatTime(stats.focusMs));
        m_statCompleted->setText(QString::number(stats.completed));
        m_statCities->setText(QString::number(stats.cities));
        m_statDistance->setText(QStringLiteral("%1 km").arg(qRound(stats.distanceKm)));
    }

    QStringList signatureParts;
    for (const auto &session : m_controller.state().sessions) {
        if (session.status == Flight::Status::Running || session.status == Flight::Status::Paused) continue;
        signatureParts.append(QStringLiteral("%1|%2|%3|%4|%5")
            .arg(session.id, Flight::statusName(session.status))
            .arg(session.activeMs).arg(session.targetMs).arg(session.demo ? 1 : 0));
    }
    const QString signature = QStringLiteral("filter=%1\n%2")
        .arg(m_showDemoHistory ? QStringLiteral("demo") : QStringLiteral("normal"),
             signatureParts.join(QLatin1Char('\n')));
    if (signature != m_historyFingerprint) {
        m_historyFingerprint = signature;
        updateHistoryRows();
    }
}

void MainWindow::updateHistoryRows() {
    while (auto *item = m_historyRowsLayout->takeAt(0)) {
        if (auto *widget = item->widget()) widget->deleteLater();
        delete item;
    }
    m_normalHistoryButton->setChecked(!m_showDemoHistory);
    m_demoHistoryButton->setChecked(m_showDemoHistory);

    QVector<Flight::Session> sessions;
    for (const auto &session : m_controller.state().sessions) {
        const bool final = session.status == Flight::Status::Completed || session.status == Flight::Status::Cancelled;
        if (final && session.demo == m_showDemoHistory) sessions.append(session);
    }
    std::sort(sessions.begin(), sessions.end(), [](const auto &left, const auto &right) {
        return left.startedAt > right.startedAt;
    });

    if (sessions.isEmpty()) {
        auto *empty = plainLabel(m_showDemoHistory
            ? QStringLiteral("Belum ada sesi demo.")
            : QStringLiteral("Belum ada penerbangan normal."), QStringLiteral("historyEmptyState"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(90);
        m_historyRowsLayout->addWidget(empty);
    } else {
        for (const auto &session : sessions) {
            auto *row = card();
            row->setObjectName(QStringLiteral("historyEntry"));
            auto *layout = new QVBoxLayout(row);
            layout->setContentsMargins(12, 10, 12, 10);
            layout->setSpacing(5);
            auto *codes = plainLabel(routeCodes(session.route), QStringLiteral("historyRoute"));
            codes->setObjectName(QStringLiteral("routeCodes"));
            auto *cities = plainLabel(routeCities(session.route), QStringLiteral("historyCities"));
            auto *activity = plainLabel(session.activity.isEmpty()
                ? QStringLiteral("Waktu untuk fokus") : wrappedActivity(session.activity), QStringLiteral("historyActivity"));
            activity->setToolTip(session.activity);
            auto *date = plainLabel(session.startedAt.toLocalTime().toString(QStringLiteral("dd MMM yyyy · HH:mm")),
                                    QStringLiteral("historyDate"));
            auto *duration = plainLabel(QStringLiteral("%1  /  %2")
                .arg(Flight::formatTime(session.activeMs), Flight::formatTime(session.targetMs)),
                QStringLiteral("historyDuration"));
            auto *status = plainLabel(sessionStatusText(session.status)
                + (session.demo ? QStringLiteral(" · MODE DEMO") : QString()), QStringLiteral("historyStatus"));
            layout->addWidget(codes);
            layout->addWidget(cities);
            layout->addWidget(activity);
            layout->addWidget(date);
            layout->addWidget(duration);
            layout->addWidget(status);
            m_historyRowsLayout->addWidget(row);
        }
    }
    m_historyRowsLayout->addStretch(1);
}

void MainWindow::syncSettings() {
    const auto &preferences = m_controller.state().preferences;
    const QSignalBlocker rotateBlocker(m_autoRotateCheck);
    const QSignalBlocker lightingBlocker(m_lightingCombo);
    if (m_autoRotateCheck->isChecked() != preferences.autoRotate)
        m_autoRotateCheck->setChecked(preferences.autoRotate);
    const int lightingIndex = m_lightingCombo->findData(preferences.lightingMode);
    if (lightingIndex >= 0 && m_lightingCombo->currentIndex() != lightingIndex)
        m_lightingCombo->setCurrentIndex(lightingIndex);
}

void MainWindow::setStatus(const QString &message, bool success) {
    m_statusLabel->setText(message);
    m_statusLabel->setProperty("success", success);
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_statusLabel->update();
}

void MainWindow::updateSaveControls() {
    const bool dirty = m_controller.hasUnsavedChanges();
    m_retrySaveButton->setEnabled(dirty);
    if (dirty && m_lastPersistenceSuccess) {
        m_lastPersistenceSuccess = false;
        setStatus(QStringLiteral("Perubahan belum tersimpan. Simpan ulang sebelum memulai atau melanjutkan."), false);
    }
    if (m_homeNewButton) m_homeNewButton->setEnabled(!dirty);
    if (m_homeResumeButton) m_homeResumeButton->setEnabled(!dirty);
    if (m_startButton) m_startButton->setEnabled(!dirty);
    if (m_homeNextButton) m_homeNextButton->setEnabled(!dirty);
}

void MainWindow::populateRoutePicker() {
    const Flight::Route *firstEnabled = nullptr;
    for (const auto &route : m_catalog.routes()) {
        if (route.enabled) { firstEnabled = &route; break; }
    }
    if (firstEnabled) m_selectedRouteId = firstEnabled->id;
    m_updatingRouteControls = true;
    m_originCombo->clear();
    for (const auto &route : m_catalog.routes()) {
        if (!route.enabled) continue;
        bool found = false;
        for (int i = 0; i < m_originCombo->count(); ++i) {
            if (m_originCombo->itemData(i).toString() == route.origin.iata) { found = true; break; }
        }
        if (!found) m_originCombo->addItem(QStringLiteral("%1 (%2)").arg(route.origin.city, route.origin.iata),
                                           route.origin.iata);
    }
    m_updatingRouteControls = false;
    syncRouteControls();
}

void MainWindow::populateDestinations(const QString &originIata) {
    m_destinationCombo->clear();
    for (const auto &route : m_catalog.routes()) {
        if (!route.enabled || route.origin.iata != originIata) continue;
        m_destinationCombo->addItem(QStringLiteral("%1 (%2)").arg(route.destination.city, route.destination.iata),
                                    route.id);
    }
}

void MainWindow::syncRouteControls() {
    const auto *route = selectedRoute();
    if (!route) return;
    m_updatingRouteControls = true;
    const QSignalBlocker originBlocker(m_originCombo);
    const QSignalBlocker destinationBlocker(m_destinationCombo);
    const int originIndex = m_originCombo->findData(route->origin.iata);
    if (originIndex >= 0) m_originCombo->setCurrentIndex(originIndex);
    populateDestinations(route->origin.iata);
    const int destinationIndex = m_destinationCombo->findData(route->id);
    if (destinationIndex >= 0) m_destinationCombo->setCurrentIndex(destinationIndex);
    m_updatingRouteControls = false;
}

const Flight::Route *MainWindow::selectedRoute() const {
    const auto *route = m_catalog.find(m_selectedRouteId);
    if (route && route->enabled) return route;
    for (const auto &candidate : m_catalog.routes()) if (candidate.enabled) return &candidate;
    return nullptr;
}

bool MainWindow::hasLiveSession(const std::optional<Flight::Session> &snapshot) const {
    return snapshot && (snapshot->status == Flight::Status::Running || snapshot->status == Flight::Status::Paused);
}

void MainWindow::openRoutePicker() {
    const auto snapshot = m_controller.session();
    if (hasLiveSession(snapshot)) {
        setStatus(QStringLiteral("Lanjutkan atau akhiri perjalanan yang sedang aktif sebelum memilih rute lain."), false);
        setPage(Page::Home);
        return;
    }
    if (snapshot && (snapshot->status == Flight::Status::Completed || snapshot->status == Flight::Status::Cancelled))
        m_showReadyAfterFinal = true;
    syncRouteControls();
    setPage(Page::Routes);
}

void MainWindow::startSelectedFlight() {
    if (m_controller.hasUnsavedChanges()) {
        setStatus(QStringLiteral("Perubahan belum tersimpan. Pilih Coba simpan lagi sebelum memulai."), false);
        return;
    }
    const auto snapshot = m_controller.session();
    if (hasLiveSession(snapshot)) {
        setStatus(QStringLiteral("Masih ada perjalanan aktif. Lanjutkan atau akhiri sesi tersebut."), false);
        setPage(Page::Home);
        return;
    }
    const auto *route = selectedRoute();
    if (!route) {
        setStatus(QStringLiteral("Rute tidak tersedia."), false);
        return;
    }
    if (m_controller.startSession(route->id, m_activityInput->text().trimmed(), m_demoCheck->isChecked())) {
        m_showReadyAfterFinal = false;
        setPage(Page::Home);
    } else if (hasLiveSession(m_controller.session())) {
        setPage(Page::Home);
    }
}

void MainWindow::togglePauseResume() {
    const auto snapshot = m_controller.session();
    if (!snapshot) return;
    if (snapshot->status == Flight::Status::Paused && m_controller.hasUnsavedChanges()) {
        setStatus(QStringLiteral("Perubahan belum tersimpan. Simpan ulang sebelum melanjutkan."), false);
        return;
    }
    if (snapshot->status == Flight::Status::Running)
        m_controller.pauseSession();
    else if (snapshot->status == Flight::Status::Paused)
        m_controller.resumeSession();
}

void MainWindow::confirmCancelFlight() {
    const auto snapshot = m_controller.session();
    if (!hasLiveSession(snapshot)) return;
    QMessageBox dialog(QMessageBox::Warning, QStringLiteral("Akhiri sesi?"),
        QStringLiteral("Penerbangan %1 akan diakhiri dan dicatat sebagai dibatalkan.")
            .arg(routeCodes(snapshot->route)), QMessageBox::NoButton, this);
    auto *cancel = dialog.addButton(QStringLiteral("Akhiri sesi"), QMessageBox::DestructiveRole);
    auto *keep = dialog.addButton(QStringLiteral("Lanjutkan penerbangan"), QMessageBox::RejectRole);
    dialog.setDefaultButton(keep);
    dialog.exec();
    if (dialog.clickedButton() != cancel) return;
    if (m_controller.cancelSession()) {
        m_showReadyAfterFinal = true;
        setPage(Page::Home);
    }
}

void MainWindow::updatePreferences() {
    Flight::Preferences preferences = m_controller.state().preferences;
    preferences.autoRotate = m_autoRotateCheck->isChecked();
    preferences.lightingMode = m_lightingCombo->currentData().toString();
    if (!m_controller.updatePreferences(preferences)) refreshFromController();
}

void MainWindow::loadCredits() {
    QFile file(QStringLiteral(":/assets/credits.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        m_creditsText->setText(QStringLiteral("Data credits tidak tersedia pada resource aplikasi."));
        return;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        m_creditsText->setText(QStringLiteral("Data credits tidak dapat dibaca."));
        return;
    }
    QStringList lines;
    for (const auto &entry : document.array()) {
        if (!entry.isObject()) continue;
        const auto object = entry.toObject();
        if (!object.value(QStringLiteral("name")).isString() || !object.value(QStringLiteral("nim")).isString()) continue;
        const QString name = cleanResourceText(object.value(QStringLiteral("name")).toString());
        const QString nim = cleanResourceText(object.value(QStringLiteral("nim")).toString());
        if (name.isEmpty() || nim.isEmpty()) continue;
        lines << QStringLiteral("Nama: %1\nNIM: %2").arg(name, nim);
    }
    m_creditsText->setText(lines.isEmpty()
        ? QStringLiteral("Belum ada data pembuat yang dapat ditampilkan.")
        : lines.join(QStringLiteral("\n\n")));
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (m_closePrepared) {
        event->accept();
        return;
    }
    if (m_closeInProgress) {
        event->ignore();
        return;
    }
    m_closeInProgress = true;
    for (;;) {
        if (m_controller.prepareClose() && !m_controller.hasUnsavedChanges()) {
            m_closePrepared = true;
            m_closeInProgress = false;
            event->accept();
            return;
        }
        QMessageBox dialog(QMessageBox::Warning, QStringLiteral("Data belum tersimpan"),
            QStringLiteral("Penerbangan dijeda saat aplikasi ditutup. Data belum berhasil disimpan."),
            QMessageBox::NoButton, this);
        auto *retry = dialog.addButton(QStringLiteral("Coba lagi"), QMessageBox::AcceptRole);
        auto *returnToApp = dialog.addButton(QStringLiteral("Kembali ke aplikasi"), QMessageBox::RejectRole);
        dialog.setDefaultButton(retry);
        dialog.exec();
        if (dialog.clickedButton() != retry || dialog.clickedButton() == returnToApp) break;
        if (m_controller.hasUnsavedChanges()) m_controller.retrySave();
    }
    m_closeInProgress = false;
    event->ignore();
}

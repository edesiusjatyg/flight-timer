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
#include <QKeySequence>
#include <QMessageBox>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QProgressBar>
#include <QResizeEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QShortcut>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QSpinBox>
#include <QStyle>
#include <QStringList>
#include <QTextBoundaryFinder>
#include <QScrollBar>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

namespace {

QString unsupportedOpenGLReason() {
#ifdef Q_OS_WIN
    // Qt's GL widget paint engine itself needs modern GL. Do not construct it
    // when Windows only offers the legacy GDI 1.1 context.
    QOpenGLContext probe;
    probe.setFormat(QSurfaceFormat::defaultFormat());
    if (!probe.create())
        return QStringLiteral("Driver tidak dapat membuat context desktop OpenGL 3.3 Core.");
    const auto actual = probe.format();
    const bool versionOkay = actual.majorVersion() > 3 ||
        (actual.majorVersion() == 3 && actual.minorVersion() >= 3);
    if (probe.isOpenGLES() || !versionOkay || actual.profile() != QSurfaceFormat::CoreProfile)
        return QStringLiteral("Dibutuhkan desktop OpenGL 3.3 Core. Driver menyediakan OpenGL %1.%2, profile %3. Perbarui driver grafis.")
            .arg(actual.majorVersion()).arg(actual.minorVersion()).arg(int(actual.profile()));
#endif
    return {};
}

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

class CurrentPageStack final : public QStackedWidget {
public:
    using QStackedWidget::QStackedWidget;
    QSize sizeHint() const override {
        if(!currentWidget()) return QStackedWidget::sizeHint();
        QSize hint=currentWidget()->sizeHint();
        if(currentWidget()->hasHeightForWidth() && width()>0)
            hint.setHeight(currentWidget()->heightForWidth(width()));
        return hint;
    }
    QSize minimumSizeHint() const override { return sizeHint(); }
};

class FlightWorkspace final : public QWidget {
public:
    using QWidget::QWidget;
    QWidget *scene=nullptr, *header=nullptr, *panel=nullptr, *camera=nullptr, *status=nullptr;
    QWidget *routeActions=nullptr, *boardingActions=nullptr;
    QLabel *statusText=nullptr, *sceneError=nullptr;
    QPushButton *retry=nullptr;
    QStackedWidget *pages=nullptr;
    int page=1;
    void arrange() {
        if(!scene || !header || !panel || !status || !camera) return;
        const int margin=24, top=86;
        scene->setGeometry(rect());
        header->setGeometry(margin,18,width()-2*margin,46);
        const bool statusVisible=(statusText && !statusText->isHidden())
            || (sceneError && !sceneError->isHidden()) || (retry && !retry->isHidden());
        status->setVisible(statusVisible);
        const int statusHeight=statusVisible?std::clamp(status->sizeHint().height(),52,112):0;
        const int bottom=height()-margin-(statusVisible?statusHeight+12:0);
        status->setGeometry(margin,height()-margin-statusHeight,width()-2*margin,statusHeight);
        const int available=std::max(250,bottom-top);
        int panelWidth=360, panelHeight=available, x=margin, y=top;
        if(page==0) { panelWidth=370; panelHeight=std::min(360,available); y=bottom-panelHeight; }
        if(page==2) { panelWidth=440; x=(width()-panelWidth)/2; }
        if(page==3) panelWidth=600;
        if(page==4) { panelWidth=380; x=width()-margin-panelWidth; }
        if(page==5) { panelWidth=560; x=(width()-panelWidth)/2; }
        if(page!=0 && pages && pages->currentWidget()) {
            auto *current=pages->currentWidget();
            const int contentHeight=current->hasHeightForWidth()
                ?current->heightForWidth(panelWidth-16):current->sizeHint().height();
            const int actionsHeight=page==1 && routeActions ? routeActions->sizeHint().height()
                : page==2 && boardingActions ? boardingActions->sizeHint().height() : 0;
            panelHeight=std::min(available,std::max(320,contentHeight+actionsHeight+4));
        }
        panel->setGeometry(x,y,panelWidth,panelHeight);
        camera->setGeometry(width()-margin-136,bottom-44,136,44);
        camera->setVisible(page!=4);
        header->raise(); panel->raise(); camera->raise(); status->raise();
    }
protected:
    void resizeEvent(QResizeEvent *event) override { QWidget::resizeEvent(event); arrange(); }
};

}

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
                setStatus(m_controller.hasUnsavedChanges()
                    ? QStringLiteral("Perubahan belum tersimpan. Coba simpan lagi.") : message, false);
                m_statusLabel->setToolTip(message);
            });

    if (m_scene) {
    connect(m_scene, &FlightSceneWidget::sceneError, this,
            [this](const QString &message) {
                m_sceneErrorLabel->setText(QStringLiteral("Scene tidak tersedia. Periksa Renderer di Pengaturan atau perbarui driver grafis (OpenGL 3.3 Core)."));
                m_sceneErrorLabel->setToolTip(message);
                m_sceneErrorLabel->show();
                static_cast<FlightWorkspace *>(centralWidget())->arrange();
            });
    connect(m_scene, &FlightSceneWidget::diagnosticsChanged, this,
            [this](const QString &text) {
                m_diagnosticsLabel->setText(text.isEmpty()
                    ? QStringLiteral("Informasi renderer belum tersedia.") : text);
                if (text.contains(QStringLiteral("scene error:"))) return;
                if (text.contains(QStringLiteral("Earth texture loaded; Assimp airplane GLB loaded"))) {
                    m_sceneErrorLabel->clear();
                    m_sceneErrorLabel->hide();
                } else if (text.contains(QStringLiteral("Earth texture loaded"))) {
                    m_sceneErrorLabel->setText(QStringLiteral("Model pesawat belum tersedia."));
                    m_sceneErrorLabel->show();
                }
                static_cast<FlightWorkspace *>(centralWidget())->arrange();
            });

    }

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
    auto *backShortcut=new QShortcut(QKeySequence(Qt::Key_Escape),this);
    connect(backShortcut,&QShortcut::activated,this,[this] {
        if(m_page==Page::Credits) setPage(m_pageBeforeCredits);
        else if(m_page==Page::BoardingPass) setPage(Page::Routes);
        else if(m_page==Page::History || m_page==Page::Settings) setPage(Page::Home);
    });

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
    connect(m_activityInput, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_activityCount->setText(QStringLiteral("%1 / 120 karakter").arg(text.size()));
        refreshBoardingPass();
    });
    connect(m_demoCheck, &QCheckBox::toggled, this, [this](bool demo) {
        if (demo) m_durationMode->setCurrentIndex(0);
        refreshBoardingPass();
    });
    connect(m_durationMode, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_customDurationRow->setVisible(index == 1);
        m_routePreview->setVisible(index == 0);
        populateDestinations(m_originCombo->currentData().toString());
        if (index == 1) m_demoCheck->setChecked(false);
        refreshBoardingPass();
        static_cast<FlightWorkspace *>(centralWidget())->arrange();
    });
    connect(m_customMinutes, &QSpinBox::valueChanged, this, [this] { refreshBoardingPass(); });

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

    if (m_scene) connect(m_sceneResetButton, &QPushButton::clicked, m_scene, &FlightSceneWidget::resetCamera);
    connect(m_openDataFolderButton, &QPushButton::clicked, this, [this] {
        const QUrl url = QUrl::fromLocalFile(m_controller.dataDirectory());
        if (!QDesktopServices::openUrl(url))
            setStatus(QStringLiteral("Folder data tidak dapat dibuka oleh sistem."), false);
    });

    m_diagnosticsLabel->setText(m_scene ? m_scene->diagnostics() : m_sceneUnavailableReason);
    if (!m_scene) {
        m_sceneErrorLabel->setText(QStringLiteral("Scene tidak tersedia. Perbarui driver grafis agar mendukung OpenGL 3.3 Core. Timer dan data tetap dapat digunakan."));
        m_sceneErrorLabel->setToolTip(m_sceneUnavailableReason);
        m_sceneErrorLabel->show();
        m_sceneResetButton->setEnabled(false);
    }
    setStatus(QString(), true);
    populateRoutePicker();
    loadCredits();
    setPage(Page::Home);
    refreshFromController();
}

MainWindow::~MainWindow() {

    if (m_scene) disconnect(m_scene, nullptr, this, nullptr);
}

void MainWindow::createUi() {
    setStyleSheet(QStringLiteral(
        "QMainWindow, QDialog, QMessageBox { background:#0c1018; }"
        "QWidget { color:#f3f4f7; background:transparent; font-size:14px; }"
        "QFrame#floatingPanel { background:rgba(29,34,45,246); border:1px solid #434957; border-radius:20px; }"
        "QFrame#topNavigation { background:rgba(23,28,38,239); border-radius:22px; }"
        "QFrame#errorSurface { background:#3b3023; border:1px solid #9a7949; border-radius:12px; }"
        "QLabel#brand { font-size:16px; font-weight:700; }"
        "QLabel#pageTitle, QLabel#homeTitle { font-size:25px; font-weight:650; }"
        "QLabel#pageSubtitle, QLabel#mutedText { color:#b8bfcc; }"
        "QLabel#routeCodes { font-size:22px; font-weight:600; }"
        "QLabel#homeFlightDuration { font-size:18px; }"
        "QLabel#routePreview { font-size:28px; font-weight:600; }"
        "QSpinBox#customDurationMinutes { font-size:28px; font-weight:600; }"
        "QLabel#largeTimer { font-size:45px; font-weight:550; }"
        "QLabel#metricValue { font-size:24px; font-weight:600; }"
        "QLabel#fieldLabel { color:#c8ced9; font-size:13px; }"
        "QLabel#demoStatus { color:#f1d95b; font-size:12px; }"
        "QPushButton { background:#363d4b; border:1px solid #596171; border-radius:18px; padding:8px 14px; min-height:24px; }"
        "QPushButton:hover { background:#485163; border-color:#818c9f; }"
        "QPushButton:pressed { background:#272e3a; }"
        "QPushButton:focus { border:3px solid #ffe167; }"
        "QPushButton:disabled { background:#252b35; border-color:#414958; color:#8690a1; }"
        "QPushButton[kind=\"primary\"] { background:#eeeff1; color:#141923; border-color:#eeeff1; font-weight:650; }"
        "QPushButton[kind=\"primary\"]:hover { background:#ffffff; }"
        "QPushButton[kind=\"primary\"]:disabled { background:#565f6f; border-color:#565f6f; color:#b4bdcc; }"
        "QPushButton[kind=\"primary\"]:focus { border:3px solid #ffe167; }"
        "QPushButton[nav=\"true\"] { background:transparent; border:1px solid transparent; padding:5px 12px; min-height:24px; border-radius:17px; }"
        "QPushButton[nav=\"true\"]:hover { background:#353d4c; }"
        "QPushButton[nav=\"true\"]:checked { background:#454d5d; color:#fff; }"
        "QPushButton[nav=\"true\"]:focus { border:3px solid #ffe167; }"
        "QPushButton[routeOption=\"true\"] { text-align:left; padding:9px 13px; border-radius:12px; background:#363d4b; border:1px solid transparent; min-height:36px; }"
        "QPushButton[routeOption=\"true\"]:hover { background:#475163; }"
        "QPushButton[routeOption=\"true\"]:checked { background:#f3d956; color:#171b24; border-color:#f3d956; font-weight:600; }"
        "QPushButton[routeOption=\"true\"]:focus { border:3px solid #ffe167; }"
        "QPushButton[routeOption=\"true\"]:checked:focus { border:3px solid #171b24; }"
        "QLineEdit, QComboBox, QSpinBox { background:#151c28; border:1px solid #5b6475; border-radius:10px; padding:8px 10px; min-height:24px; selection-background-color:#f3d956; selection-color:#161b24; }"
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border:2px solid #f3d956; }"
        "QComboBox QAbstractItemView { background:#242c3a; color:#f4f5f7; selection-background-color:#f3d956; selection-color:#171b24; }"
        "QCheckBox { color:#dfe3ed; spacing:9px; padding:3px; border:2px solid transparent; border-radius:8px; }"
        "QCheckBox::indicator { width:18px; height:18px; border:1px solid #a1aabc; border-radius:5px; background:#202836; }"
        "QCheckBox::indicator:checked { background:#f3d956; border-color:#f3d956; }"
        "QCheckBox:focus { color:#ffe167; border-color:#ffe167; }"
        "QProgressBar { background:#46505f; border:0; border-radius:3px; min-height:6px; max-height:6px; }"
        "QProgressBar::chunk { background:#f3d956; border-radius:3px; }"
        "QFrame#boardingTicket { background:#eeede7; border:0; border-radius:16px; }"
        "QFrame#boardingTicket QLabel { color:#20232b; background:transparent; }"
        "QLabel#boardingRouteSummary { font-size:34px; font-weight:650; }"
        "QLabel#boardingDuration { font-size:22px; font-weight:600; }"
        "QFrame#historyEntry { background:transparent; border:0; border-bottom:1px solid #4a5363; border-radius:0; }"
        "QScrollArea { border:0; background:transparent; }"
        "QScrollBar:vertical { background:transparent; width:8px; margin:2px; }"
        "QScrollBar::handle:vertical { background:#778195; min-height:24px; border-radius:3px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }"
    ));

    auto *workspace = new FlightWorkspace(this);
    setCentralWidget(workspace);
    m_sceneUnavailableReason = unsupportedOpenGLReason();
    if (m_sceneUnavailableReason.isEmpty()) {
        m_scene = new FlightSceneWidget(workspace);
        m_scene->setObjectName(QStringLiteral("flightScene"));
        workspace->scene = m_scene;
    } else {
        auto *unavailable = new QWidget(workspace);
        unavailable->setObjectName(QStringLiteral("flightSceneUnavailable"));
        workspace->scene = unavailable;
    }

    auto *header = new QFrame(workspace);
    header->setObjectName(QStringLiteral("topNavigation"));
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(18, 3, 8, 3);
    headerLayout->setSpacing(8);
    auto *brand = plainLabel(QStringLiteral("Flight Timer"), QStringLiteral("brand"));
    brand->setWordWrap(false);
    brand->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    headerLayout->addWidget(brand);
    m_demoStatus = plainLabel(QStringLiteral("Mode Demo"), QStringLiteral("demoStatus"));
    m_demoStatus->setWordWrap(false);
    m_demoStatus->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    m_demoStatus->setAccessibleName(QStringLiteral("Mode Demo aktif, tidak dihitung dalam statistik normal"));
    headerLayout->addWidget(m_demoStatus);
    headerLayout->addStretch(1);
    auto nav = [header,headerLayout](const QString &text,const QString &name) {
        auto *button=makeButton(text,name); button->setProperty("nav",true);
        button->setCheckable(true); headerLayout->addWidget(button); return button;
    };
    m_homeNavButton=nav(QStringLiteral("Beranda"),QStringLiteral("navHomeButton"));
    m_historyNavButton=nav(QStringLiteral("Riwayat"),QStringLiteral("navHistoryButton"));
    m_settingsNavButton=nav(QStringLiteral("Pengaturan"),QStringLiteral("navSettingsButton"));
    m_creditsNavButton=nav(QStringLiteral("Credits"),QStringLiteral("navCreditsButton"));
    const QList<QPushButton *> navigation={m_homeNavButton,m_historyNavButton,m_settingsNavButton,m_creditsNavButton};
    for(int i=0;i<navigation.size();++i) {
        const QKeySequence shortcut(QStringLiteral("Ctrl+%1").arg(i+1));
        navigation[i]->setShortcut(shortcut);
        navigation[i]->setToolTip(navigation[i]->text()+QStringLiteral(" (%1)").arg(shortcut.toString(QKeySequence::NativeText)));
    }
    auto *exit=makeButton(QStringLiteral("Keluar"),QStringLiteral("exitButton"));
    exit->setProperty("nav",true); headerLayout->addWidget(exit);
    connect(exit,&QPushButton::clicked,this,&QWidget::close);
    workspace->header=header;

    auto *panel = new QFrame(workspace);
    panel->setObjectName(QStringLiteral("floatingPanel"));
    auto *sideLayout = new QVBoxLayout(panel);
    sideLayout->setContentsMargins(0,0,0,0);
    sideLayout->setSpacing(0);
    auto *scroll = new QScrollArea(panel);
    scroll->setObjectName(QStringLiteral("contentScrollArea"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_panelStack = new CurrentPageStack;
    m_panelStack->setObjectName(QStringLiteral("contentPages"));
    m_panelStack->setMinimumWidth(0);
    m_panelStack->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    scroll->setWidget(m_panelStack);
    sideLayout->addWidget(scroll,1);
    workspace->panel=panel;
    workspace->pages=m_panelStack;

    m_sceneResetButton=makeButton(QStringLiteral("Reset kamera"),QStringLiteral("resetCameraButton"));
    m_sceneResetButton->setParent(workspace);
    workspace->camera=m_sceneResetButton;

    auto *errorSurface=new QFrame(workspace);
    errorSurface->setObjectName(QStringLiteral("errorSurface"));
    auto *errorLayout=new QHBoxLayout(errorSurface);
    errorLayout->setContentsMargins(14,10,14,10);
    auto *messages=new QVBoxLayout;
    m_sceneErrorLabel=plainLabel(QString(),QStringLiteral("sceneError"));
    m_statusLabel=plainLabel(QString(),QStringLiteral("applicationStatus"));
    for(auto *label:{m_sceneErrorLabel,m_statusLabel}) {
        label->setTextInteractionFlags(Qt::TextSelectableByMouse|Qt::TextSelectableByKeyboard);
        label->hide(); messages->addWidget(label);
    }
    errorLayout->addLayout(messages,1);
    m_retrySaveButton=makeButton(QStringLiteral("Coba simpan lagi"),QStringLiteral("retrySaveButton"));
    m_retrySaveButton->hide(); errorLayout->addWidget(m_retrySaveButton);
    workspace->status=errorSurface;
    workspace->statusText=m_statusLabel;
    workspace->sceneError=m_sceneErrorLabel;
    workspace->retry=m_retrySaveButton;

    QVBoxLayout *content=nullptr;
    createPage(QString(),QString(),&content);
    content->setSpacing(7);
    m_homeTitle=plainLabel(QString(),QStringLiteral("homeTitle"));
    content->addWidget(m_homeTitle);
    m_homeRoute=plainLabel(QString(),QStringLiteral("routeCodes"));
    content->addWidget(m_homeRoute);
    m_homeDuration=plainLabel(QString(),QStringLiteral("homeFlightDuration"));
    content->addWidget(m_homeDuration);
    m_homeTimer=plainLabel(QStringLiteral("00:00:00"),QStringLiteral("largeTimer"));
    content->addWidget(m_homeTimer);
    m_homeTimerCaption=plainLabel(QString(),QStringLiteral("timerCaption"));
    content->addWidget(m_homeTimerCaption);
    m_homeProgress=new QProgressBar;
    m_homeProgress->setObjectName(QStringLiteral("flightProgress"));
    m_homeProgress->setRange(0,1000); m_homeProgress->setTextVisible(false);
    content->addWidget(m_homeProgress);
    m_homeProgressText=plainLabel(QString(),QStringLiteral("progressDescription"));
    content->addWidget(m_homeProgressText);
    m_homeEta=plainLabel(QString(),QStringLiteral("estimatedArrival"));
    content->addWidget(m_homeEta);
    m_homePauseReason=plainLabel(QString(),QStringLiteral("pauseReason"));
    content->addWidget(m_homePauseReason);
    m_homeDescription=plainLabel(QString(),QStringLiteral("homeDescription"));
    content->addWidget(m_homeDescription);
    m_homeActivity=plainLabel(QString(),QStringLiteral("homeActivity"));
    content->addWidget(m_homeActivity);
    content->addStretch(1);
    m_homeResumeButton=makeButton(QStringLiteral("Lanjutkan"),QStringLiteral("resumeFlightButton"),QStringLiteral("primary"));
    m_homePauseButton=makeButton(QStringLiteral("Jeda"),QStringLiteral("pauseFlightButton"),QStringLiteral("primary"));
    m_homePauseButton->setShortcut(QKeySequence(Qt::Key_Space));
    m_homeResumeButton->setShortcut(QKeySequence(Qt::Key_Space));
    m_homePauseButton->setToolTip(QStringLiteral("Jeda (Spasi)"));
    m_homeResumeButton->setToolTip(QStringLiteral("Lanjutkan (Spasi)"));
    m_homeCancelButton=makeButton(QStringLiteral("Akhiri sesi"),QStringLiteral("cancelFlightButton"));
    m_homeNextButton=makeButton(QStringLiteral("Sesi baru"),QStringLiteral("nextFlightButton"),QStringLiteral("primary"));
    m_sessionActions=new QWidget(panel);
    auto *sessionActions=new QHBoxLayout(m_sessionActions);
    sessionActions->setContentsMargins(18,10,18,18);
    sessionActions->addWidget(m_homeResumeButton,1);
    sessionActions->addWidget(m_homePauseButton,1);
    sessionActions->addWidget(m_homeCancelButton);
    sessionActions->addWidget(m_homeNextButton,1);
    sideLayout->addWidget(m_sessionActions);

    createPage(QStringLiteral("Pilih tujuan"),QString(),&content);
    auto *originLabel=plainLabel(QStringLiteral("Dari"),QStringLiteral("fieldLabel"));
    m_originCombo=new QComboBox;
    m_originCombo->setObjectName(QStringLiteral("routeOrigin"));
    m_originCombo->setAccessibleName(QStringLiteral("Bandara asal"));
    originLabel->setBuddy(m_originCombo);
    content->addWidget(originLabel); content->addWidget(m_originCombo);
    m_destinationChoices=new QWidget;
    m_destinationChoices->setObjectName(QStringLiteral("routeDestinations"));
    m_routeChoicesLayout=new QVBoxLayout(m_destinationChoices);
    m_routeChoicesLayout->setContentsMargins(0,0,0,0);
    m_routeChoicesLayout->setSpacing(7);
    content->addWidget(m_destinationChoices);
    content->addStretch(1);
    m_routeActions=new QWidget(panel);
    workspace->routeActions=m_routeActions;
    auto *routeActions=new QVBoxLayout(m_routeActions);
    routeActions->setContentsMargins(18,10,18,18); routeActions->setSpacing(7);
    routeActions->addWidget(plainLabel(QStringLiteral("Durasi penerbangan"),QStringLiteral("fieldLabel")));
    m_routePreview=plainLabel(QString(),QStringLiteral("routePreview"));
    m_durationMode=new QComboBox;
    m_durationMode->setObjectName(QStringLiteral("durationMode"));
    m_durationMode->setAccessibleName(QStringLiteral("Mode durasi sesi"));
    m_durationMode->addItem(QStringLiteral("Penerbangan asli"),QStringLiteral("real_flight"));
    m_durationMode->addItem(QStringLiteral("Custom"),QStringLiteral("custom"));
    routeActions->addWidget(m_durationMode);
    routeActions->addWidget(m_routePreview);
    m_customDurationRow=new QWidget;
    auto *customLayout=new QHBoxLayout(m_customDurationRow);
    customLayout->setContentsMargins(0,0,0,0);
    m_customMinutes=new QSpinBox;
    m_customMinutes->setObjectName(QStringLiteral("customDurationMinutes"));
    m_customMinutes->setAccessibleName(QStringLiteral("Durasi penerbangan dalam menit, 1 sampai 1440"));
    m_customMinutes->setRange(1,1440); m_customMinutes->setValue(25);
    m_customMinutes->setSuffix(QStringLiteral(" menit"));
    customLayout->addWidget(m_customMinutes);
    routeActions->addWidget(m_customDurationRow);
    m_customDurationRow->hide();
    auto *boarding=makeButton(QStringLiteral("Pesan penerbangan"),QStringLiteral("continueToBoardingButton"),QStringLiteral("primary"));
    routeActions->addWidget(boarding); sideLayout->addWidget(m_routeActions);
    connect(boarding,&QPushButton::clicked,this,[this] {
        if(hasLiveSession(m_controller.session())) { setPage(Page::Home); return; }
        refreshBoardingPass(); setPage(Page::BoardingPass);
    });

    createPage(QStringLiteral("Boarding pass"),QString(),&content);
    auto *ticket=new QFrame; ticket->setObjectName(QStringLiteral("boardingTicket"));
    auto *ticketLayout=new QVBoxLayout(ticket);
    ticketLayout->setContentsMargins(20,22,20,22); ticketLayout->setSpacing(12);
    m_boardingSummary=plainLabel(QString(),QStringLiteral("boardingRouteSummary"));
    ticketLayout->addWidget(m_boardingSummary);
    m_boardingCities=plainLabel(QString(),QStringLiteral("boardingCities"));
    ticketLayout->addWidget(m_boardingCities);
    m_boardingDistance=plainLabel(QString(),QStringLiteral("boardingDistance"));
    ticketLayout->addWidget(m_boardingDistance);
    m_boardingActivityLabel=plainLabel(QString(),QStringLiteral("boardingActivity"));
    ticketLayout->addWidget(m_boardingActivityLabel);
    auto *rule=new QFrame; rule->setFrameShape(QFrame::HLine);
    rule->setStyleSheet(QStringLiteral("color:#999da4;background:#999da4;max-height:1px;"));
    ticketLayout->addWidget(rule);
    m_boardingDuration=plainLabel(QString(),QStringLiteral("boardingDuration"));
    ticketLayout->addWidget(m_boardingDuration);
    content->addWidget(ticket);
    auto *activityLabel=plainLabel(QStringLiteral("Aktivitas (opsional)"),QStringLiteral("fieldLabel"));
    m_activityInput=new QLineEdit;
    m_activityInput->setObjectName(QStringLiteral("activityInput"));
    m_activityInput->setAccessibleName(QStringLiteral("Aktivitas opsional, maksimal 120 karakter"));
    m_activityInput->setMaxLength(120);
    activityLabel->setBuddy(m_activityInput);
    content->addWidget(activityLabel); content->addWidget(m_activityInput);
    m_activityCount=plainLabel(QStringLiteral("0 / 120 karakter"),QStringLiteral("activityCharacterCount"));
    content->addWidget(m_activityCount);
    m_demoCheck=new QCheckBox(QStringLiteral("Mode Demo · 60 detik"));
    m_demoCheck->setObjectName(QStringLiteral("demoModeCheck"));
    m_demoCheck->setAccessibleName(QStringLiteral("Mode Demo, durasi 60 detik, tidak masuk statistik normal"));
    content->addWidget(m_demoCheck);
    content->addStretch(1);
    m_boardingActions=new QWidget(panel);
    workspace->boardingActions=m_boardingActions;
    auto *boardingActions=new QHBoxLayout(m_boardingActions);
    boardingActions->setContentsMargins(18,10,18,18);
    auto *back=makeButton(QStringLiteral("Ubah rute"),QStringLiteral("boardingBackButton"));
    m_startButton=makeButton(QStringLiteral("Mulai penerbangan"),QStringLiteral("startFlightButton"),QStringLiteral("primary"));
    boardingActions->addWidget(back); boardingActions->addWidget(m_startButton,1);
    sideLayout->addWidget(m_boardingActions);
    connect(back,&QPushButton::clicked,this,[this]{setPage(Page::Routes);});

    createPage(QStringLiteral("Riwayat"),QString(),&content);
    auto *metrics=new QGridLayout;
    metrics->setHorizontalSpacing(24); metrics->setVerticalSpacing(16);
    auto metric=[metrics](const QString &title,const QString &name,QLabel **value,int row,int column) {
        auto *layout=new QVBoxLayout;
        layout->setSpacing(3);
        layout->addWidget(plainLabel(title,QStringLiteral("fieldLabel")));
        *value=plainLabel(QStringLiteral("—"),name);
        (*value)->setProperty("metric",true);
        (*value)->setStyleSheet(QStringLiteral("font-size:24px;font-weight:600;"));
        layout->addWidget(*value); metrics->addLayout(layout,row,column);
    };
    metric(QStringLiteral("Waktu fokus"),QStringLiteral("statFocus"),&m_statFocus,0,0);
    metric(QStringLiteral("Selesai"),QStringLiteral("statCompleted"),&m_statCompleted,0,1);
    metric(QStringLiteral("Kota"),QStringLiteral("statCities"),&m_statCities,1,0);
    metric(QStringLiteral("Jarak"),QStringLiteral("statDistance"),&m_statDistance,1,1);
    content->addLayout(metrics); content->addSpacing(12);
    auto *filters=new QHBoxLayout;
    m_normalHistoryButton=makeButton(QStringLiteral("Normal"),QStringLiteral("historyNormalButton"));
    m_demoHistoryButton=makeButton(QStringLiteral("Mode Demo"),QStringLiteral("historyDemoButton"));
    m_normalHistoryButton->setCheckable(true); m_demoHistoryButton->setCheckable(true);
    filters->addWidget(m_normalHistoryButton); filters->addWidget(m_demoHistoryButton);
    content->addLayout(filters);
    m_historyRows=new QWidget; m_historyRows->setObjectName(QStringLiteral("historyRows"));
    m_historyRowsLayout=new QVBoxLayout(m_historyRows);
    m_historyRowsLayout->setContentsMargins(0,0,0,0); m_historyRowsLayout->setSpacing(8);
    content->addWidget(m_historyRows); content->addStretch(1);

    createPage(QStringLiteral("Pengaturan"),QString(),&content);
    m_autoRotateCheck=new QCheckBox(QStringLiteral("Rotasi globe otomatis"));
    m_autoRotateCheck->setObjectName(QStringLiteral("autoRotateCheck"));
    content->addWidget(m_autoRotateCheck);
    auto *lightLabel=plainLabel(QStringLiteral("Pencahayaan"),QStringLiteral("fieldLabel"));
    m_lightingCombo=new QComboBox; m_lightingCombo->setObjectName(QStringLiteral("lightingModeCombo"));
    m_lightingCombo->setAccessibleName(QStringLiteral("Pencahayaan scene"));
    m_lightingCombo->addItem(QStringLiteral("Malam"),QStringLiteral("night"));
    m_lightingCombo->addItem(QStringLiteral("Siang"),QStringLiteral("day"));
    lightLabel->setBuddy(m_lightingCombo);
    content->addWidget(lightLabel); content->addWidget(m_lightingCombo);
    auto *reset=makeButton(QStringLiteral("Reset kamera"),QStringLiteral("settingsResetCameraButton"));
    if (m_scene) connect(reset,&QPushButton::clicked,m_scene,&FlightSceneWidget::resetCamera);
    else reset->setEnabled(false);
    content->addWidget(reset); content->addSpacing(12);
    content->addWidget(plainLabel(QStringLiteral("Folder data"),QStringLiteral("fieldLabel")));
    m_dataDirectoryLabel=plainLabel(m_controller.dataDirectory(),QStringLiteral("dataDirectory"));
    m_dataDirectoryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse|Qt::TextSelectableByKeyboard);
    content->addWidget(m_dataDirectoryLabel);
    m_openDataFolderButton=makeButton(QStringLiteral("Buka folder data"),QStringLiteral("openDataFolderButton"));
    content->addWidget(m_openDataFolderButton); content->addSpacing(12);
    content->addWidget(plainLabel(QStringLiteral("Renderer"),QStringLiteral("fieldLabel")));
    m_diagnosticsLabel=plainLabel(QString(),QStringLiteral("rendererDiagnostics"));
    m_diagnosticsLabel->setTextInteractionFlags(Qt::TextSelectableByMouse|Qt::TextSelectableByKeyboard);
    content->addWidget(m_diagnosticsLabel); content->addStretch(1);

    createPage(QStringLiteral("Credits"),QString(),&content);
    m_creditsText=plainLabel(QString(),QStringLiteral("creditsContent"));
    m_creditsText->setTextInteractionFlags(Qt::TextSelectableByMouse|Qt::TextSelectableByKeyboard);
    m_creditsText->setMinimumHeight(220);
    content->addWidget(m_creditsText);
    m_creditsBackButton=makeButton(QStringLiteral("Kembali"),QStringLiteral("creditsBackButton"));
    content->addWidget(m_creditsBackButton); content->addStretch(1);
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
    if (!title.isEmpty()) {
        auto *heading = plainLabel(title, QStringLiteral("pageTitle"));
        layout->addWidget(heading);
    }
    if (!subtitle.isEmpty()) {
        auto *description = plainLabel(subtitle, QStringLiteral("pageSubtitle"));
        layout->addWidget(description);
    }
    m_panelStack->addWidget(page);
    if (contentLayout) *contentLayout = layout;
    return page;
}

void MainWindow::setPage(Page page) {
    if(page==Page::Home) {
        const auto session=m_controller.session();
        const bool completed=session && session->status==Flight::Status::Completed && !m_showReadyAfterFinal;
        if(!hasLiveSession(session) && !completed) page=Page::Routes;
    }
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
    auto *workspace=static_cast<FlightWorkspace *>(centralWidget());
    workspace->page=static_cast<int>(m_page);
    workspace->arrange();
}

void MainWindow::refreshScene(const std::optional<Flight::Session> &snapshot) {
    if (!m_scene) return;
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
    m_homeTitle->setVisible(landed);
    m_sessionActions->setVisible(m_page == Page::Home && (live || landed));
    const Flight::Route *route = (snapshot && (live || landed)) ? &snapshot->route : selectedRoute();
    if (route) {
        m_homeRoute->setText(routeCodes(*route));
        m_homeRoute->setToolTip(routeCities(*route));
        const qint64 duration=(snapshot && (live || landed)) ? snapshot->targetMs : route->durationSeconds*1000;
        m_homeDuration->setText(QStringLiteral("Durasi penerbangan: %1").arg(Flight::formatTime(duration)));
    }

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
        m_homeTitle->setText(running ? QStringLiteral("Sesi berlangsung") : QStringLiteral("Sesi dijeda"));
        m_homeDescription->setText(snapshot->activity.isEmpty()
            ? QString()
            : QStringLiteral("Aktivitas: %1").arg(wrappedActivity(snapshot->activity)));
        m_homeDescription->setToolTip(snapshot->activity);
        m_homeTimer->setText(Flight::formatTime(remaining));
        m_homeTimerCaption->setText(running ? QStringLiteral("WAKTU FOKUS TERSISA")
                                            : QStringLiteral("WAKTU TERSISA · DIJEDA"));
        m_homeProgress->setValue(qRound(progress * 1000.0));
        m_homeProgressText->setText(QStringLiteral("%1% · %2")
            .arg(qRound(progress * 100.0)).arg(distanceText(snapshot->route)));
        if (running) {
            m_homeEta->setText(QStringLiteral("Estimasi tiba %1")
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
        m_homeTitle->setText(QStringLiteral("Sesi selesai"));
        m_homeDescription->setText(m_controller.hasUnsavedChanges()
            ? QStringLiteral("Durasi tercapai. Hasil belum tersimpan; coba simpan lagi.")
            : QString());
        m_homeDescription->setToolTip(QString());
        if (!snapshot->activity.isEmpty()) {
            m_homeActivity->setText(QStringLiteral("Aktivitas: %1").arg(wrappedActivity(snapshot->activity)));
            m_homeActivity->setToolTip(snapshot->activity);
            m_homeActivity->show();
        }
        m_homeTimer->setText(Flight::formatTime(snapshot->activeMs));
        m_homeTimerCaption->setText(m_controller.hasUnsavedChanges()
            ? QStringLiteral("BELUM TERSIMPAN · COBA SIMPAN LAGI")
            : QStringLiteral("DURASI FOKUS"));
        m_homeProgress->setValue(1000);
        m_homeProgressText->setText(QStringLiteral("100% · %1").arg(distanceText(snapshot->route)));
        m_homeNextButton->show();
    } else {
        m_homeTitle->setText(QStringLiteral("Pilih rute"));
        m_homeDescription->clear();
    }

    m_homeDescription->setVisible(!m_homeDescription->text().isEmpty());
}

void MainWindow::refreshRoutePreview() {
    const auto *route = selectedRoute();
    if (!route) {
        m_routePreview->setText(QStringLiteral("Tidak ada rute yang tersedia."));
        return;
    }
    m_routePreview->setText(Flight::formatTime(route->durationSeconds * 1000));
}

void MainWindow::refreshBoardingPass() {
    if (!m_boardingSummary) return;
    const auto *route = selectedRoute();
    if (!route) {
        m_boardingSummary->setText(QStringLiteral("Rute tidak tersedia."));
        return;
    }
    const bool demo = m_demoCheck && m_demoCheck->isChecked();
    const bool custom = !demo && m_durationMode->currentIndex() == 1;
    m_boardingSummary->setText(routeCodes(*route));
    m_boardingCities->setText(route->origin.city + QStringLiteral(" → ") + route->destination.city);
    m_boardingDistance->setText(distanceText(*route));
    m_boardingDuration->setText(QStringLiteral("Durasi penerbangan: %1")
        .arg(demo ? QStringLiteral("60 detik")
                  : durationText(custom ? qint64(m_customMinutes->value()) * 60 : route->durationSeconds)));
    m_boardingActivityLabel->setText(QStringLiteral("Aktivitas: %1")
        .arg(wrappedActivity(m_activityInput->text().trimmed())));
    m_boardingActivityLabel->setVisible(!m_activityInput->text().trimmed().isEmpty());
    m_boardingActivityLabel->setToolTip(m_activityInput->text().trimmed());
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
        auto *empty = plainLabel(QStringLiteral("Belum ada sesi"), QStringLiteral("historyEmptyState"));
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
            auto *activity = plainLabel(wrappedActivity(session.activity), QStringLiteral("historyActivity"));
            activity->setToolTip(session.activity);
            activity->setVisible(!session.activity.isEmpty());
            auto *date = plainLabel(session.startedAt.toLocalTime().toString(QStringLiteral("dd MMM yyyy · HH:mm")),
                                    QStringLiteral("historyDate"));
            auto *duration = plainLabel(QStringLiteral("Durasi penerbangan: %1 / %2")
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
    m_statusLabel->setToolTip(QString());
    m_statusLabel->setText(message);
    m_statusLabel->setVisible(!message.isEmpty());
    m_statusLabel->setProperty("success", success);
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_statusLabel->update();
    static_cast<FlightWorkspace *>(centralWidget())->arrange();
}

void MainWindow::updateSaveControls() {
    const bool dirty = m_controller.hasUnsavedChanges();
    m_retrySaveButton->setEnabled(dirty);
    m_retrySaveButton->setVisible(dirty);
    if (dirty && m_lastPersistenceSuccess) {
        m_lastPersistenceSuccess = false;
        setStatus(QStringLiteral("Perubahan belum tersimpan. Simpan ulang sebelum memulai atau melanjutkan."), false);
    }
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
    while(auto *item=m_routeChoicesLayout->takeAt(0)) { delete item->widget(); delete item; }
    for(const auto &route:m_catalog.routes()) {
        if(!route.enabled || route.origin.iata!=originIata) continue;
        const QString title=QStringLiteral("%1   %2").arg(route.destination.iata,route.destination.city);
        const QString duration=m_durationMode->currentIndex()==1 ? QString()
            : QStringLiteral("\n%1").arg(durationText(route.durationSeconds));
        auto *option=makeButton(title+duration,
            QStringLiteral("routeOption_%1").arg(route.id));
        option->setParent(m_destinationChoices);
        option->setProperty("routeOption",true);
        option->setProperty("routeId",route.id);
        option->setCheckable(true); option->setAutoExclusive(true);
        option->setChecked(route.id==m_selectedRouteId);
        option->setAccessibleName(QStringLiteral("%1, %2, %3")
            .arg(route.destination.city,route.destination.iata,durationText(route.durationSeconds)));
        m_routeChoicesLayout->addWidget(option);
        connect(option,&QPushButton::clicked,this,[this,id=route.id] {
            if(hasLiveSession(m_controller.session())) { setPage(Page::Home); return; }
            m_selectedRouteId=id; refreshFromController();
        });
    }
}

void MainWindow::syncRouteControls() {
    const auto *route=selectedRoute(); if(!route) return;
    m_updatingRouteControls=true;
    const QSignalBlocker blocker(m_originCombo);
    const int originIndex=m_originCombo->findData(route->origin.iata);
    if(originIndex>=0) m_originCombo->setCurrentIndex(originIndex);
    populateDestinations(route->origin.iata);
    m_updatingRouteControls=false;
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
    m_durationMode->setCurrentIndex(0);
    m_demoCheck->setChecked(false);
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
    const bool demo=m_demoCheck->isChecked();
    const qint64 customSeconds=!demo && m_durationMode->currentIndex()==1
        ? qint64(m_customMinutes->value())*60 : 0;
    if (m_controller.startSession(route->id, m_activityInput->text().trimmed(), demo, customSeconds)) {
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
        m_controller.pauseSession(QString());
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
        lines << QStringLiteral("%1 - %2").arg(name, nim);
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

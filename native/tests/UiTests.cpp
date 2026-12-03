#include "MainWindow.h"
#include "core/SessionController.h"
#include "graphics/FlightSceneWidget.h"
#include "graphics/ModelLoader.h"
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QSpinBox>
#include <QImage>
#include <QPushButton>
#include <QProcess>
#include <QOpenGLContext>
#include <QWheelEvent>
#include <QSignalSpy>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <QtTest>

class UiFailingStore final : public Flight::LocalStore {
public:
    using Flight::LocalStore::LocalStore;
    bool fail = false;
    bool save(const Flight::AppState &state,QString &error) override {
        if(fail) { error="Injected completion write failure"; return false; }
        return Flight::LocalStore::save(state,error);
    }
};

class UiTests : public QObject {
    Q_OBJECT
    Flight::RouteCatalog catalog;
    QString outputDirectory;
    QPushButton *button(QWidget &root,const QString &text) {
        for(auto b:root.findChildren<QPushButton *>()) if(b->text()==text && b->isVisible()) return b;
        return nullptr;
    }
    void capture(QWidget &window,const QString &name) {
        QVERIFY2(window.grab().save(outputDirectory+"/"+name+".png"),"Screenshot could not be saved");
    }
    void captureAt(QWidget &window,const QSize &size,const QString &name) {
        window.resize(size); QTest::qWait(100); QCOMPARE(window.size(),size); capture(window,name);
    }
private slots:
    void initTestCase() {
        QApplication::setStyle("Fusion");
        const int fontId=QFontDatabase::addApplicationFont(":/assets/fonts/Manrope.ttf");
        QVERIFY(fontId>=0);
        const auto families=QFontDatabase::applicationFontFamilies(fontId);
        QVERIFY(!families.isEmpty()); QApplication::setFont(QFont(families.first(),10));
        QSurfaceFormat format; format.setVersion(3,3); format.setProfile(QSurfaceFormat::CoreProfile);
        format.setRenderableType(QSurfaceFormat::OpenGL); format.setDepthBufferSize(24);
        QSurfaceFormat::setDefaultFormat(format);
        QString error; QVERIFY2(catalog.load(error),qPrintable(error));
        outputDirectory=qEnvironmentVariable("FLIGHT_TEST_ARTIFACTS","/tmp/flighttimer-ui-evidence");
        QVERIFY(QDir().mkpath(outputDirectory));
    }
    void importedModel() {
        QFile file(":/assets/airplane.glb");
        QVERIFY2(file.open(QIODevice::ReadOnly),"Bundled GLB must exist");
        QVector<FlightGraphics::ModelMesh> meshes; QString error;
        QVERIFY2(FlightGraphics::ModelLoader::loadGlb(file.readAll(),meshes,error),qPrintable(error));
        QVERIFY(!meshes.isEmpty());
        qsizetype triangles=0;
        for(const auto &mesh:meshes) { QVERIFY(!mesh.positions.isEmpty()); QCOMPARE(mesh.positions.size(),mesh.normals.size()); triangles+=mesh.indices.size()/3; }
        QVERIFY(triangles>20);
        QVERIFY(!FlightGraphics::ModelLoader::loadGlb("not a GLB",meshes,error));
    }
    void desktopScreensAndCreditsPreserveSession() {
        QTemporaryDir directory; Flight::LocalStore store(directory.path()); qint64 now=0;
        Flight::SessionController controller(store,catalog,nullptr,[&](){return now;});
        MainWindow window(controller,catalog);
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        // The host desktop may tile windows to a narrower screen. Test the actual
        // target client sizes without altering the user's window-manager settings.
        window.setWindowFlag(Qt::X11BypassWindowManagerHint,true);
#endif
        auto scene=window.findChild<FlightSceneWidget *>(); QVERIFY(scene);
        QSignalSpy errors(scene,&FlightSceneWidget::sceneError);
        QVERIFY(controller.initialize({}));
        auto cameraPreferences=controller.state().preferences;
        cameraPreferences.autoRotate=false;
        QVERIFY(controller.updatePreferences(cameraPreferences));
        window.resize(1280,720); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.resize(1280,720); QTest::qWait(200);
        QCOMPARE(window.size(),QSize(1280,720));
        QTRY_VERIFY_WITH_TIMEOUT(scene->isValid(),10000);
        QTest::qWait(500);
        QVERIFY2(errors.isEmpty(),"OpenGL scene initialization failed");
        const auto info=scene->diagnostics(); QVERIFY(!info.isEmpty());
        QFile diagnostic(outputDirectory+"/renderer.txt"); QVERIFY(diagnostic.open(QIODevice::WriteOnly)); diagnostic.write(info.toUtf8()); diagnostic.close();
        capture(window,"booking-initial-1280x720");
        QVERIFY(!window.findChild<QPushButton *>("newFlightButton"));
        auto origin=window.findChild<QComboBox *>("routeOrigin"); QVERIFY(origin);
        QVERIFY(origin->isVisible());
        origin->setCurrentIndex(origin->findData("SIN"));
        QCOMPARE(origin->currentData().toString(),QStringLiteral("SIN"));
        QPushButton *sinKix=nullptr; int sinOptions=0;
        for(auto option:window.findChildren<QPushButton *>()) {
            if(!option->property("routeOption").toBool()) continue;
            ++sinOptions;
            QVERIFY(option->isCheckable());
            QVERIFY(!option->property("routeId").toString().isEmpty());
            if(option->property("routeId").toString()==QStringLiteral("SIN-KIX")) sinKix=option;
        }
        QCOMPARE(sinOptions,3); QVERIFY(sinKix);
        QTRY_VERIFY(sinKix->isVisible()); QVERIFY(sinKix->isCheckable());
        QCOMPARE(sinKix->property("routeId").toString(),QStringLiteral("SIN-KIX"));
        QTest::mouseClick(sinKix,Qt::LeftButton); QVERIFY(sinKix->isChecked());
        captureAt(window,QSize(1280,720),"booking-1280x720");
        captureAt(window,QSize(1024,640),"booking-1024x640");
        auto routeDuration=window.findChild<QLabel *>("routePreview"); QVERIFY(routeDuration);
        QVERIFY2(routeDuration->visibleRegion().contains(routeDuration->rect()),
                 "Selected flight duration must stay fully visible at minimum size");
        origin->setCurrentIndex(origin->findData("CGK"));
        QCOMPARE(origin->currentData().toString(),QStringLiteral("CGK"));
        auto cgkSub=window.findChild<QPushButton *>("routeOption_CGK-SUB"); QVERIFY(cgkSub);
        QTRY_VERIFY(cgkSub->isVisible()); QVERIFY(cgkSub->property("routeOption").toBool());
        QCOMPARE(cgkSub->property("routeId").toString(),QStringLiteral("CGK-SUB"));
        QTest::mouseClick(cgkSub,Qt::LeftButton); QVERIFY(cgkSub->isChecked());
        captureAt(window,QSize(1280,720),"booking-selected-1280x720");
        captureAt(window,QSize(1024,640),"booking-selected-1024x640");
        auto board=window.findChild<QPushButton *>("continueToBoardingButton"); QVERIFY(board);
        QTest::mouseClick(board,Qt::LeftButton); QTest::qWait(50);
        auto activity=window.findChild<QLineEdit *>("activityInput"); QVERIFY(activity); QVERIFY(activity->isVisible());
        captureAt(window,QSize(1280,720),"boarding-1280x720");
        captureAt(window,QSize(1024,640),"boarding-1024x640");
        activity->setText(QString(120,'W'));
        auto demo=window.findChild<QCheckBox *>("demoModeCheck"); QVERIFY(demo); QVERIFY(demo->isVisible()); demo->setChecked(true);
        captureAt(window,QSize(1280,720),"boarding-long-1280x720");
        captureAt(window,QSize(1024,640),"boarding-long-1024x640");
        auto boardingActivity=window.findChild<QLabel *>("boardingActivity"); QVERIFY(boardingActivity);
        QCOMPARE(boardingActivity->text().count('W'),120);
        QVERIFY(boardingActivity->text().contains(QChar(0x200b)));
        auto contentScroll=window.findChild<QScrollArea *>("contentScrollArea"); QVERIFY(contentScroll);
        contentScroll->ensureWidgetVisible(boardingActivity); QTest::qWait(50);
        captureAt(window,QSize(1024,640),"boarding-activity-1024x640");
        captureAt(window,QSize(1280,720),"boarding-activity-1280x720");
        auto start=window.findChild<QPushButton *>("startFlightButton"); QVERIFY(start);
        QTest::mouseClick(start,Qt::LeftButton);
        QVERIFY(controller.session().has_value()); QCOMPARE(controller.session()->targetMs,60000);
        QCOMPARE(controller.session()->route.id,QStringLiteral("CGK-SUB"));
        QCOMPARE(controller.session()->activity,QString(120,'W')); QVERIFY(controller.session()->demo);
        auto duration=window.findChild<QLabel *>("homeFlightDuration"); QVERIFY(duration);
        QVERIFY(duration->isVisible()); QCOMPARE(duration->font().pixelSize(),18);
        QCOMPARE(duration->text(),QStringLiteral("Durasi penerbangan: 00:01:00"));
        auto timer=window.findChild<QLabel *>("largeTimer"); QVERIFY(timer); QVERIFY(timer->isVisible());
        QVERIFY(timer->font().pixelSize()>=40);
        now=15000; controller.evaluate();
        const QString id=controller.session()->id;
        auto credits=button(window,"Credits"); QVERIFY(credits); QTest::mouseClick(credits,Qt::LeftButton);
        auto demoStatus=window.findChild<QLabel *>("demoStatus"); QVERIFY(demoStatus); QVERIFY(demoStatus->isVisible());
        now+=15000; controller.evaluate();
        QCOMPARE(controller.session()->id,id); QCOMPARE(controller.session()->status,Flight::Status::Running);
        QCOMPARE(controller.session()->activeMs,30000);
        captureAt(window,QSize(1280,720),"credits-during-session");
        captureAt(window,QSize(1024,640),"credits-during-session-1024x640");
        auto creditsContent=window.findChild<QLabel *>("creditsContent"); QVERIFY(creditsContent);
        QCOMPARE(creditsContent->text(),QStringLiteral(
            "Edesius Jaty Giovanni - 245150200111021\n\n"
            "Alia Atikah Sana - 245150207111053\n\n"
            "Bagas Aditha Pratama - 245150207111030\n\n"
            "Yoga Kurniawan - 245150200111012"));
        auto home=window.findChild<QPushButton *>("navHomeButton"); QVERIFY(home); QTest::mouseClick(home,Qt::LeftButton);
        QTest::qWait(100); captureAt(window,QSize(1280,720),"flight-1280x720");
        captureAt(window,QSize(1024,640),"flight-1024x640");
        const QImage cameraBefore=scene->grabFramebuffer();
        const QPoint cameraPoint=scene->rect().center();
        QCOMPARE(window.childAt(scene->mapTo(&window,cameraPoint)),scene);
        QWheelEvent zoom(QPointF(cameraPoint),QPointF(scene->mapToGlobal(cameraPoint)),QPoint(),QPoint(0,120),
                         Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QApplication::sendEvent(scene,&zoom); QVERIFY(zoom.isAccepted()); QTest::qWait(100);
        QVERIFY(scene->grabFramebuffer()!=cameraBefore);
        auto stack=window.findChild<QStackedWidget *>("contentPages"); QVERIFY(stack);
        auto scroll=window.findChild<QScrollArea *>("contentScrollArea"); QVERIFY(scroll);
        QVERIFY2(stack->width()<=scroll->viewport()->width(),"Long activity must not widen and clip all panels");
        for(const auto &name:{"pauseFlightButton","cancelFlightButton"}) {
            auto action=window.findChild<QPushButton *>(name); QVERIFY(action);
            QVERIFY(action->isVisible());
            QVERIFY2(window.rect().contains(QRect(action->mapTo(&window,QPoint()),action->size())),"Flight action must fit in the window");
            QVERIFY(!action->visibleRegion().isEmpty());
        }
        auto activityDescription=window.findChild<QLabel *>("homeDescription"); QVERIFY(activityDescription);
        QCOMPARE(activityDescription->text().count('W'),120);
        QVERIFY(activityDescription->text().contains(QChar(0x200b)));
        scroll->ensureWidgetVisible(activityDescription); QTest::qWait(50);
        captureAt(window,QSize(1024,640),"flight-activity-1024x640");
        captureAt(window,QSize(1280,720),"flight-activity-1280x720");
        scroll->verticalScrollBar()->setValue(0);
        QVERIFY(controller.pauseSession()); const auto paused=controller.session()->activeMs;
        captureAt(window,QSize(1024,640),"paused-1024x640");
        captureAt(window,QSize(1280,720),"paused-1280x720");
        auto resume=window.findChild<QPushButton *>("resumeFlightButton"); QVERIFY(resume);
        QVERIFY(!resume->visibleRegion().isEmpty());
        auto pausedCancel=window.findChild<QPushButton *>("cancelFlightButton"); QVERIFY(pausedCancel);
        QVERIFY(pausedCancel->isVisible()); QVERIFY(!pausedCancel->visibleRegion().isEmpty());
        QVERIFY(window.rect().contains(QRect(pausedCancel->mapTo(&window,QPoint()),pausedCancel->size())));
        now+=100000; controller.evaluate(); QCOMPARE(controller.session()->activeMs,paused);
        auto settings=window.findChild<QPushButton *>("navSettingsButton"); QVERIFY(settings); QTest::mouseClick(settings,Qt::LeftButton);
        captureAt(window,QSize(1024,640),"settings-1024x640");
        captureAt(window,QSize(1280,720),"settings-1280x720");
        QTest::mouseClick(home,Qt::LeftButton);
        QVERIFY(controller.resumeSession()); now+=30000; controller.evaluate();
        QCOMPARE(controller.session()->status,Flight::Status::Completed);
        QCOMPARE(controller.stats().focusMs,0);
        captureAt(window,QSize(1024,640),"landing-1024x640");
        captureAt(window,QSize(1280,720),"landing-1280x720");
        auto next=window.findChild<QPushButton *>("nextFlightButton"); QVERIFY(next); QVERIFY(!next->visibleRegion().isEmpty());
        QLabel *landingActivity=nullptr;
        for(auto label:window.findChildren<QLabel *>()) if(label->isVisible() && label->text().count('W')==120) { landingActivity=label; break; }
        QVERIFY(landingActivity); scroll->ensureWidgetVisible(landingActivity); QTest::qWait(50);
        captureAt(window,QSize(1024,640),"landing-activity-1024x640");
        captureAt(window,QSize(1280,720),"landing-activity-1280x720");
        auto history=window.findChild<QPushButton *>("navHistoryButton"); QVERIFY(history); QTest::mouseClick(history,Qt::LeftButton);
        captureAt(window,QSize(1024,640),"history-1024x640");
        captureAt(window,QSize(1280,720),"history-1280x720");
        auto demoHistory=window.findChild<QPushButton *>("historyDemoButton"); QVERIFY(demoHistory);
        QTest::mouseClick(demoHistory,Qt::LeftButton); QTest::qWait(50);
        QCOMPARE(window.findChildren<QWidget *>("historyEntry").size(),1);
        captureAt(window,QSize(1024,640),"history-demo-1024x640");
        captureAt(window,QSize(1280,720),"history-demo-1280x720");
        auto historyActivity=window.findChild<QLabel *>("historyActivity"); QVERIFY(historyActivity);
        QCOMPARE(historyActivity->text().count('W'),120);
        scroll->ensureWidgetVisible(historyActivity); QTest::qWait(50);
        captureAt(window,QSize(1024,640),"history-activity-1024x640");
        captureAt(window,QSize(1280,720),"history-activity-1280x720");
        QVERIFY(window.close());
        auto loaded=store.load(); QVERIFY(loaded.ok); QCOMPARE(loaded.state.sessions.size(),1);
    }
    void customDurationKeepsRouteReferenceAndDefaultsBackToRealFlight() {
        QTemporaryDir directory; Flight::LocalStore store(directory.path()); qint64 now=0;
        Flight::SessionController controller(store,catalog,nullptr,[&](){return now;});
        MainWindow window(controller,catalog);
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        window.setWindowFlag(Qt::X11BypassWindowManagerHint,true);
#endif
        window.show(); QVERIFY(controller.initialize({})); QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto mode=window.findChild<QComboBox *>("durationMode"); QVERIFY(mode);
        auto minutes=window.findChild<QSpinBox *>("customDurationMinutes"); QVERIFY(minutes);
        QCOMPARE(mode->currentData().toString(),QStringLiteral("real_flight"));
        QVERIFY(!minutes->isVisible());
        mode->setCurrentIndex(mode->findData("custom")); minutes->setValue(25);
        QTRY_VERIFY(minutes->isVisible());
        QTest::qWait(50);
        QVERIFY(minutes->visibleRegion().contains(minutes->rect()));
        captureAt(window,QSize(1280,720),"booking-custom-1280x720");
        captureAt(window,QSize(1024,640),"booking-custom-1024x640");
        auto board=window.findChild<QPushButton *>("continueToBoardingButton"); QVERIFY(board);
        QTest::mouseClick(board,Qt::LeftButton); QTest::qWait(50);
        auto target=window.findChild<QLabel *>("boardingDuration"); QVERIFY(target);
        QCOMPARE(target->text(),QStringLiteral("Durasi penerbangan: 25 menit"));
        captureAt(window,QSize(1024,640),"boarding-custom-1024x640");
        auto start=window.findChild<QPushButton *>("startFlightButton"); QVERIFY(start);
        // The Linux harness bypasses the window manager for fixed-size captures;
        // activate the Qt window explicitly before exercising keyboard focus.
        QApplication::setActiveWindow(&window);
        auto demo=window.findChild<QCheckBox *>("demoModeCheck"); QVERIFY(demo);
        demo->setFocus(); QTRY_VERIFY(demo->hasFocus());
        capture(window,"boarding-checkbox-focus-1024x640");
        auto activity=window.findChild<QLineEdit *>("activityInput"); QVERIFY(activity);
        activity->setFocus(); QTRY_VERIFY(activity->hasFocus());
        capture(window,"boarding-field-focus-1024x640");
        start->setFocus();
        QTRY_VERIFY(start->hasFocus());
        capture(window,"boarding-keyboard-focus-1024x640");
        QTest::keyClick(start,Qt::Key_Space);
        QVERIFY(controller.session()); QVERIFY(controller.session()->customDuration);
        QVERIFY(!controller.session()->demo); QCOMPARE(controller.session()->targetMs,1500000);
        QCOMPARE(controller.session()->route.durationSeconds,5700);
        auto duration=window.findChild<QLabel *>("homeFlightDuration"); QVERIFY(duration);
        QCOMPARE(duration->text(),QStringLiteral("Durasi penerbangan: 00:25:00"));
        now=300000; controller.evaluate();
        captureAt(window,QSize(1024,640),"flight-custom-1024x640");
        QVERIFY(controller.pauseSession()); now+=60000; controller.evaluate();
        QCOMPARE(controller.session()->activeMs,300000);
        QVERIFY(controller.resumeSession()); now+=1200000; controller.evaluate();
        QCOMPARE(controller.session()->status,Flight::Status::Completed);
        QCOMPARE(controller.stats().focusMs,1500000); QCOMPARE(controller.stats().completed,1);
        captureAt(window,QSize(1024,640),"landing-custom-1024x640");
        auto history=window.findChild<QPushButton *>("navHistoryButton"); QVERIFY(history);
        QTest::mouseClick(history,Qt::LeftButton);
        auto historyDuration=window.findChild<QLabel *>("historyDuration"); QVERIFY(historyDuration);
        QVERIFY(historyDuration->text().contains("00:25:00"));
        captureAt(window,QSize(1024,640),"history-custom-1024x640");
        auto loaded=store.load(); QVERIFY(loaded.ok); QCOMPARE(loaded.state.sessions.size(),1);
        QVERIFY(loaded.state.sessions.first().customDuration); QCOMPARE(loaded.state.sessions.first().targetMs,1500000);
        auto home=window.findChild<QPushButton *>("navHomeButton"); QVERIFY(home);
        QTest::mouseClick(home,Qt::LeftButton);
        auto next=window.findChild<QPushButton *>("nextFlightButton"); QVERIFY(next);
        QTest::mouseClick(next,Qt::LeftButton);
        QCOMPARE(mode->currentData().toString(),QStringLiteral("real_flight"));
        QVERIFY(!minutes->isVisible());
        QVERIFY(window.close());
    }
    void completionSaveFailureNeverClaimsSuccess() {
        for(const auto &activity:{QString(),QStringLiteral("Finish report")}) {
            QTemporaryDir directory; UiFailingStore store(directory.path()); qint64 now=0;
            Flight::SessionController controller(store,catalog,nullptr,[&](){return now;});
            MainWindow window(controller,catalog);
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            window.setWindowFlag(Qt::X11BypassWindowManagerHint,true);
#endif
            QVERIFY(controller.initialize({})); window.resize(1024,640); window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window)); window.resize(1024,640);
            QVERIFY(controller.startSession("CGK-SUB",activity,false));
            auto home=window.findChild<QPushButton *>("navHomeButton"); QVERIFY(home);
            QTest::mouseClick(home,Qt::LeftButton);
            store.fail=true; now=controller.session()->targetMs; controller.evaluate();
            QVERIFY(controller.hasUnsavedChanges()); QCOMPARE(controller.session()->status,Flight::Status::Completed);
            auto description=window.findChild<QLabel *>("homeDescription"); QVERIFY(description);
            QVERIFY(description->text().contains("belum tersimpan"));
            auto next=window.findChild<QPushButton *>("nextFlightButton"); QVERIFY(next); QVERIFY(!next->isEnabled());
            QVERIFY(next->isVisible()); QVERIFY(!next->visibleRegion().isEmpty());
            QVERIFY(window.rect().contains(QRect(next->mapTo(&window,QPoint()),next->size())));
            auto retry=window.findChild<QPushButton *>("retrySaveButton"); QVERIFY(retry); QVERIFY(retry->isEnabled());
            auto status=window.findChild<QLabel *>("applicationStatus");
            QVERIFY(status);
            QVERIFY(!status->text().contains("Injected"));
            QVERIFY(status->toolTip().contains("Injected completion write failure"));
            QTest::qWait(50);
            const QString captureName=activity.isEmpty()?QStringLiteral("save-failure-empty"):QStringLiteral("save-failure-activity");
            captureAt(window,QSize(1024,640),captureName+"-1024x640");
            captureAt(window,QSize(1280,720),captureName+"-1280x720");
            const auto stats=controller.stats();
            store.fail=false; QTest::mouseClick(retry,Qt::LeftButton);
            QVERIFY(!controller.hasUnsavedChanges()); QVERIFY(next->isEnabled());
            QVERIFY(!description->text().contains("belum tersimpan"));
            QCOMPARE(controller.stats().focusMs,stats.focusMs); QCOMPARE(controller.stats().completed,1);
            QCOMPARE(store.load().state.sessions.size(),1); QVERIFY(window.close());
        }
    }
    void actualProcessRecoveryAndSingleWriter() {
        QTemporaryDir directory(QDir::tempPath()+QString::fromUtf8("/Flight Timer café-XXXXXX"));
        QVERIFY(directory.isValid());
        Flight::LocalStore store(directory.path()); Flight::AppState seed;
        Flight::Session session; session.id="process-recovery-session"; session.route=catalog.routes().first();
        session.targetMs=60000; session.activeMs=5000; session.demo=true; session.status=Flight::Status::Running;
        session.startedAt=QDateTime::currentDateTimeUtc().addDays(-1);
        seed.revision=1; seed.activeSessionId=session.id; seed.sessions.append(session);
        QString error; QVERIFY2(store.save(seed,error),qPrintable(error));
        const QString executable=QCoreApplication::applicationDirPath()+"/FlightTimerApp"
#ifdef Q_OS_WIN
            ".exe"
#endif
            ;
        QProcess first;
        first.setWorkingDirectory(directory.path());
        first.start(executable,{"--data-dir",directory.path()}); QVERIFY(first.waitForStarted(10000));
        QTRY_VERIFY_WITH_TIMEOUT(store.load().state.revision>=2,10000);
        QCOMPARE(store.load().state.sessions.first().status,Flight::Status::Paused);
        QCOMPARE(store.load().state.sessions.first().activeMs,5000);
        const auto revision=store.load().state.revision;
        QProcess second; second.setWorkingDirectory(directory.path()); second.start(executable,{"--data-dir",directory.path()});
        QVERIFY(second.waitForStarted(10000)); QVERIFY(second.waitForFinished(10000));
        QCOMPARE(second.exitCode(),0); QCOMPARE(store.load().state.revision,revision);
        QCOMPARE(first.state(),QProcess::Running);
        first.kill(); QVERIFY(first.waitForFinished(10000));
        QProcess reopened; reopened.setWorkingDirectory(directory.path()); reopened.start(executable,{"--data-dir",directory.path()});
        QVERIFY(reopened.waitForStarted(10000)); QTRY_VERIFY_WITH_TIMEOUT(store.load().state.revision>revision,10000);
        QCOMPARE(store.load().state.sessions.first().activeMs,5000);
        QCOMPARE(store.load().state.sessions.first().status,Flight::Status::Paused);
        reopened.kill(); QVERIFY(reopened.waitForFinished(10000));
    }
    void nonCoreContextReportsRequirementAndKeepsControls() {
        QTemporaryDir directory; Flight::LocalStore store(directory.path()); qint64 now=0;
        Flight::SessionController controller(store,catalog,nullptr,[&](){return now;});
        MainWindow window(controller,catalog);
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        window.setWindowFlag(Qt::X11BypassWindowManagerHint,true);
#endif
        auto scene=window.findChild<FlightSceneWidget *>(); QVERIFY(scene);
        // Exercise the actual context-validation branch with a compatibility
        // context, rather than replacing the renderer's validation result.
        QSurfaceFormat incompatible; incompatible.setRenderableType(QSurfaceFormat::OpenGL);
        incompatible.setVersion(2,1); incompatible.setProfile(QSurfaceFormat::CompatibilityProfile);
        incompatible.setDepthBufferSize(24); scene->setFormat(incompatible);
        QSignalSpy errors(scene,&FlightSceneWidget::sceneError);
        QVERIFY(controller.initialize({})); window.resize(1024,640); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window)); window.resize(1024,640);
        QTest::qWait(200);
        if (scene->context() && scene->context()->isValid()) {
            const auto actual=scene->context()->format();
            if (!scene->context()->isOpenGLES() && actual.profile()==QSurfaceFormat::CoreProfile
                && (actual.majorVersion()>3 || (actual.majorVersion()==3 && actual.minorVersion()>=3)))
                QSKIP("Driver promoted the compatibility request to a conforming Core context; failure path cannot be forced here.");
        }
        QTRY_VERIFY_WITH_TIMEOUT(!errors.isEmpty(),5000);
        QVERIFY(errors.first().first().toString().contains("OpenGL 3.3 Core"));
        QVERIFY(!scene->diagnostics().contains("Assimp airplane GLB loaded"));
        QVERIFY(controller.startSession("CGK-SUB","Renderer error test",true));
        auto home=window.findChild<QPushButton *>("navHomeButton"); QVERIFY(home);
        QTest::mouseClick(home,Qt::LeftButton);
        now=15000; controller.evaluate(); QCOMPARE(controller.session()->activeMs,15000);
        auto pause=window.findChild<QPushButton *>("pauseFlightButton"); QVERIFY(pause);
        QVERIFY(pause->isVisible()); QVERIFY(pause->isEnabled());
        QTest::mouseClick(pause,Qt::LeftButton); QCOMPARE(controller.session()->status,Flight::Status::Paused);
        QTest::qWait(100); capture(window,"non-core-context-session-controls");
        QVERIFY(window.close()); QCOMPARE(store.load().state.sessions.first().activeMs,15000);
    }
};
QTEST_MAIN(UiTests)
#include "UiTests.moc"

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
#include <QPushButton>
#include <QProcess>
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
        QVERIFY(controller.initialize({})); window.resize(1280,720); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.resize(1280,720); QTest::qWait(200);
        QCOMPARE(window.size(),QSize(1280,720));
        QTRY_VERIFY_WITH_TIMEOUT(scene->isValid(),10000);
        QTest::qWait(500);
        QVERIFY2(errors.isEmpty(),"OpenGL scene initialization failed");
        const auto info=scene->diagnostics(); QVERIFY(!info.isEmpty());
        QFile diagnostic(outputDirectory+"/renderer.txt"); QVERIFY(diagnostic.open(QIODevice::WriteOnly)); diagnostic.write(info.toUtf8()); diagnostic.close();
        capture(window,"home-1280x720");
        auto newFlight=window.findChild<QPushButton *>("newFlightButton"); QVERIFY(newFlight);
        QTest::mouseClick(newFlight,Qt::LeftButton);
        auto origin=window.findChild<QComboBox *>("routeOrigin"); QVERIFY(origin);
        auto destination=window.findChild<QComboBox *>("routeDestination"); QVERIFY(destination);
        origin->setCurrentIndex(origin->findData("SIN")); QCOMPARE(destination->count(),3);
        destination->setCurrentIndex(destination->findData("SIN-KIX"));
        capture(window,"route-picker-1280x720");
        origin->setCurrentIndex(origin->findData("CGK"));
        destination->setCurrentIndex(destination->findData("CGK-SUB"));
        auto activity=window.findChild<QLineEdit *>("activityInput"); QVERIFY(activity); activity->setText(QString(120,'W'));
        auto demo=window.findChild<QCheckBox *>("demoModeCheck"); QVERIFY(demo); demo->setChecked(true);
        auto board=window.findChild<QPushButton *>("continueToBoardingButton"); QVERIFY(board);
        QTest::mouseClick(board,Qt::LeftButton); QTest::qWait(50);
        capture(window,"boarding-1280x720");
        window.resize(1024,640); QTest::qWait(50); capture(window,"boarding-1024x640");
        auto boardingActivity=window.findChild<QLabel *>("boardingActivity"); QVERIFY(boardingActivity);
        QCOMPARE(boardingActivity->text().count('W'),120);
        QVERIFY(boardingActivity->text().contains(QChar(0x200b)));
        auto contentScroll=window.findChild<QScrollArea *>("contentScrollArea"); QVERIFY(contentScroll);
        contentScroll->ensureWidgetVisible(boardingActivity); QTest::qWait(50); capture(window,"boarding-activity-1024x640");
        window.resize(1280,720); QTest::qWait(50);
        auto start=window.findChild<QPushButton *>("startFlightButton"); QVERIFY(start);
        QTest::mouseClick(start,Qt::LeftButton);
        QVERIFY(controller.session().has_value()); QCOMPARE(controller.session()->targetMs,60000);
        auto reference=window.findChild<QLabel *>("homeReferenceDuration"); QVERIFY(reference);
        QVERIFY(reference->text().contains("01:35:00"));
        now=15000; controller.evaluate();
        const QString id=controller.session()->id;
        auto credits=button(window,"Credits"); QVERIFY(credits); QTest::mouseClick(credits,Qt::LeftButton);
        auto demoStatus=window.findChild<QLabel *>("demoStatus"); QVERIFY(demoStatus); QVERIFY(demoStatus->isVisible());
        now+=15000; controller.evaluate();
        QCOMPARE(controller.session()->id,id); QCOMPARE(controller.session()->status,Flight::Status::Running);
        QCOMPARE(controller.session()->activeMs,30000);
        capture(window,"credits-during-session");
        bool containsFourth=false;
        for(auto label:window.findChildren<QLabel *>()) if(label->text().contains("NAMA ANGGOTA 4")) containsFourth=true;
        QVERIFY(containsFourth);
        auto home=button(window,"Beranda"); QVERIFY(home); QTest::mouseClick(home,Qt::LeftButton);
        QTest::qWait(100); capture(window,"flight-50-percent");
        window.resize(1024,640); QTest::qWait(100); capture(window,"flight-1024x640");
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
        scroll->ensureWidgetVisible(activityDescription); QTest::qWait(50); capture(window,"flight-activity-1024x640");
        scroll->verticalScrollBar()->setValue(0);
        QVERIFY(controller.pauseSession()); const auto paused=controller.session()->activeMs;
        capture(window,"paused-1024x640");
        auto resume=window.findChild<QPushButton *>("resumeFlightButton"); QVERIFY(resume);
        QVERIFY(!resume->visibleRegion().isEmpty());
        now+=100000; controller.evaluate(); QCOMPARE(controller.session()->activeMs,paused);
        auto settings=button(window,"Pengaturan"); QVERIFY(settings); QTest::mouseClick(settings,Qt::LeftButton);
        capture(window,"settings-1024x640");
        QTest::mouseClick(button(window,"Beranda"),Qt::LeftButton);
        QVERIFY(controller.resumeSession()); now+=30000; controller.evaluate();
        QCOMPARE(controller.session()->status,Flight::Status::Completed);
        QCOMPARE(controller.stats().focusMs,0);
        capture(window,"landing-1024x640");
        auto next=window.findChild<QPushButton *>("nextFlightButton"); QVERIFY(next); QVERIFY(!next->visibleRegion().isEmpty());
        QLabel *landingActivity=nullptr;
        for(auto label:window.findChildren<QLabel *>()) if(label->isVisible() && label->text().count('W')==120) { landingActivity=label; break; }
        QVERIFY(landingActivity); scroll->ensureWidgetVisible(landingActivity); QTest::qWait(50); capture(window,"landing-activity-1024x640");
        auto history=button(window,"Riwayat"); QVERIFY(history); QTest::mouseClick(history,Qt::LeftButton);
        capture(window,"history-1024x640");
        auto demoHistory=window.findChild<QPushButton *>("historyDemoButton"); QVERIFY(demoHistory);
        QTest::mouseClick(demoHistory,Qt::LeftButton); QTest::qWait(50);
        QCOMPARE(window.findChildren<QWidget *>("historyEntry").size(),1);
        capture(window,"history-demo-1024x640");
        auto historyActivity=window.findChild<QLabel *>("historyActivity"); QVERIFY(historyActivity);
        QCOMPARE(historyActivity->text().count('W'),120);
        scroll->ensureWidgetVisible(historyActivity); QTest::qWait(50); capture(window,"history-activity-1024x640");
        QVERIFY(window.close());
        auto loaded=store.load(); QVERIFY(loaded.ok); QCOMPARE(loaded.state.sessions.size(),1);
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
            store.fail=true; now=controller.session()->targetMs; controller.evaluate();
            QVERIFY(controller.hasUnsavedChanges()); QCOMPARE(controller.session()->status,Flight::Status::Completed);
            auto description=window.findChild<QLabel *>("homeDescription"); QVERIFY(description);
            QVERIFY(description->text().contains("belum tersimpan"));
            auto next=window.findChild<QPushButton *>("nextFlightButton"); QVERIFY(next); QVERIFY(!next->isEnabled());
            auto retry=window.findChild<QPushButton *>("retrySaveButton"); QVERIFY(retry); QVERIFY(retry->isEnabled());
            QTest::qWait(50); capture(window,activity.isEmpty()?"save-failure-empty":"save-failure-activity");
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
};
QTEST_MAIN(UiTests)
#include "UiTests.moc"

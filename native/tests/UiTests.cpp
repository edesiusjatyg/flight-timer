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
#include <QStackedWidget>
#include <QPushButton>
#include <QProcess>
#include <QSignalSpy>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <QtTest>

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
        auto start=window.findChild<QPushButton *>("startFlightButton"); QVERIFY(start);
        QTest::mouseClick(start,Qt::LeftButton);
        QVERIFY(controller.session().has_value()); QCOMPARE(controller.session()->targetMs,60000);
        now=15000; controller.evaluate();
        const QString id=controller.session()->id;
        auto credits=button(window,"Credits"); QVERIFY(credits); QTest::mouseClick(credits,Qt::LeftButton);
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
        QVERIFY(controller.pauseSession()); const auto paused=controller.session()->activeMs;
        now+=100000; controller.evaluate(); QCOMPARE(controller.session()->activeMs,paused);
        auto settings=button(window,"Pengaturan"); QVERIFY(settings); QTest::mouseClick(settings,Qt::LeftButton);
        capture(window,"settings-1024x640");
        QTest::mouseClick(button(window,"Beranda"),Qt::LeftButton);
        QVERIFY(controller.resumeSession()); now+=30000; controller.evaluate();
        QCOMPARE(controller.session()->status,Flight::Status::Completed);
        QCOMPARE(controller.stats().focusMs,0);
        capture(window,"landing-1024x640");
        auto history=button(window,"Riwayat"); QVERIFY(history); QTest::mouseClick(history,Qt::LeftButton);
        capture(window,"history-1024x640");
        auto demoHistory=window.findChild<QPushButton *>("historyDemoButton"); QVERIFY(demoHistory);
        QTest::mouseClick(demoHistory,Qt::LeftButton); QTest::qWait(50);
        QCOMPARE(window.findChildren<QWidget *>("historyEntry").size(),1);
        capture(window,"history-demo-1024x640");
        QVERIFY(window.close());
        auto loaded=store.load(); QVERIFY(loaded.ok); QCOMPARE(loaded.state.sessions.size(),1);
    }
    void actualProcessRecoveryAndSingleWriter() {
        QTemporaryDir directory;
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
        first.start(executable,{"--data-dir",directory.path()}); QVERIFY(first.waitForStarted(10000));
        QTRY_VERIFY_WITH_TIMEOUT(store.load().state.revision>=2,10000);
        QCOMPARE(store.load().state.sessions.first().status,Flight::Status::Paused);
        QCOMPARE(store.load().state.sessions.first().activeMs,5000);
        const auto revision=store.load().state.revision;
        QProcess second; second.start(executable,{"--data-dir",directory.path()});
        QVERIFY(second.waitForStarted(10000)); QVERIFY(second.waitForFinished(10000));
        QCOMPARE(second.exitCode(),0); QCOMPARE(store.load().state.revision,revision);
        QCOMPARE(first.state(),QProcess::Running);
        first.kill(); QVERIFY(first.waitForFinished(10000));
        QProcess reopened; reopened.start(executable,{"--data-dir",directory.path()});
        QVERIFY(reopened.waitForStarted(10000)); QTRY_VERIFY_WITH_TIMEOUT(store.load().state.revision>revision,10000);
        QCOMPARE(store.load().state.sessions.first().activeMs,5000);
        QCOMPARE(store.load().state.sessions.first().status,Flight::Status::Paused);
        reopened.kill(); QVERIFY(reopened.waitForFinished(10000));
    }
};
QTEST_MAIN(UiTests)
#include "UiTests.moc"

#include "MainWindow.h"
#include "core/SessionController.h"
#include <QAbstractNativeEventFilter>
#include <QApplication>
#include <QCommandLineParser>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QSurfaceFormat>
#include <QTimer>
#ifdef Q_OS_WIN
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

class PowerEvents final : public QAbstractNativeEventFilter {
public:
    explicit PowerEvents(Flight::SessionController &controller):m_controller(controller) {}
    bool nativeEventFilter(const QByteArray &,void *message,qintptr *result) override {
#ifdef Q_OS_WIN
        const auto msg=static_cast<MSG *>(message);
        if(msg->message==WM_POWERBROADCAST) {
            if(msg->wParam==PBT_APMSUSPEND) m_controller.suspend();
            else if(msg->wParam==PBT_APMRESUMEAUTOMATIC || msg->wParam==PBT_APMRESUMESUSPEND) m_controller.resumed();
            else return false;
            *result=TRUE; return true;
        }
        if(msg->message==WM_QUERYENDSESSION) {
            *result=m_controller.prepareClose()?TRUE:FALSE; return true;
        }
#else
        Q_UNUSED(message); Q_UNUSED(result);
#endif
        return false;
    }
private:
    Flight::SessionController &m_controller;
};
int main(int argc,char **argv) {
    QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
    QSurfaceFormat format; format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3,3); format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24); format.setStencilBufferSize(8); format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);
    QCoreApplication::setOrganizationName("FlightTimer");
    QCoreApplication::setApplicationName("FlightTimer");
    QCoreApplication::setApplicationVersion("5.1.0");
    QApplication::setStyle("Fusion");
    const int fontId=QFontDatabase::addApplicationFont(":/assets/fonts/Manrope.ttf");
    if(fontId>=0) {
        const auto families=QFontDatabase::applicationFontFamilies(fontId);
        if(!families.isEmpty()) QApplication::setFont(QFont(families.first(),10));
    }
    QCommandLineParser parser; parser.setApplicationDescription("Flight Timer — offline focus journeys");
    parser.addHelpOption(); parser.addVersionOption();
    parser.addOption({"data-dir","Use an isolated profile directory (development/testing).","directory"});
    parser.process(app);
    const QString directory=parser.isSet("data-dir")?QDir(parser.value("data-dir")).absolutePath():
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/app-data";
    if(!QDir().mkpath(directory)) { QMessageBox::critical(nullptr,"Folder data tidak tersedia",directory); return 1; }
    QLockFile lock(directory+"/profile.lock"); lock.setStaleLockTime(0);
    QString profileIdentity=QDir(directory).canonicalPath();
#ifdef Q_OS_WIN
    profileIdentity=profileIdentity.toCaseFolded();
#endif
    const QString serverName="FlightTimer-"+QString::fromLatin1(QCryptographicHash::hash(profileIdentity.toUtf8(),QCryptographicHash::Sha256).toHex().left(24));
    if(!lock.tryLock(0)) {
        if(lock.error()!=QLockFile::LockFailedError) {
            QMessageBox::critical(nullptr,"Profil tidak dapat dikunci","Periksa izin tulis folder data:\n"+directory);
            return 1;
        }
        QLocalSocket socket;
        socket.connectToServer(serverName);
        if(socket.waitForConnected(2000)) {
            socket.write("activate\n"); socket.flush(); socket.waitForBytesWritten(500); return 0;
        }
        QMessageBox::information(nullptr,"Flight Timer sudah berjalan","Profil sedang digunakan. Buka jendela Flight Timer yang sudah aktif, atau coba lagi setelah proses tersebut selesai.");
        return 0;
    }
    QLocalServer server; QLocalServer::removeServer(serverName);
    if(!server.listen(serverName)) { QMessageBox::critical(nullptr,"Komunikasi lokal gagal",server.errorString()); return 1; }
    Flight::RouteCatalog catalog; QString error;
    if(!catalog.load(error)) { QMessageBox::critical(nullptr,"Katalog tidak tersedia",error); return 1; }
    Flight::LocalStore store(directory);
    auto loaded=store.load();
    if(!loaded.ok) {
        if(!loaded.needsReset) { QMessageBox::critical(nullptr,"Data tidak dapat dibuka",loaded.message); return 1; }
        QMessageBox question(QMessageBox::Warning,"Pemulihan data",loaded.message+"\n\nBuat profil baru setelah mengamankan kedua file lama?",QMessageBox::NoButton);
        auto reset=question.addButton("Amankan dan Buat Profil Baru",QMessageBox::DestructiveRole);
        question.addButton("Keluar",QMessageBox::RejectRole); question.exec();
        if(question.clickedButton()!=reset) return 1;
        if(!store.archiveAndReset(error)) { QMessageBox::critical(nullptr,"Reset dibatalkan",error); return 1; }
        loaded=store.load();
        if(!loaded.ok) { QMessageBox::critical(nullptr,"Data tidak dapat dibuka",loaded.message); return 1; }
    }
    Flight::SessionController controller(store,catalog);
    // MainWindow connects persistence feedback before initialization can fail.
    MainWindow window(controller,catalog);
    PowerEvents power(controller); app.installNativeEventFilter(&power);
    QObject::connect(&server,&QLocalServer::newConnection,&window,[&](){
        while(auto socket=server.nextPendingConnection()) { socket->disconnectFromServer(); socket->deleteLater(); }
        window.showNormal(); window.raise(); window.activateWindow();
    });
    window.show();
    controller.initialize(loaded.state);
    if(loaded.recoveredBackup) QTimer::singleShot(0,&window,[&](){ QMessageBox::information(&window,"Backup dipulihkan",loaded.message); });
    const int code=app.exec(); app.removeNativeEventFilter(&power); return code;
}

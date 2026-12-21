#include "mainwindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include <QCommandLineParser>
#include <QLocalServer>
#include <QLocalSocket>
#include <QObject>



static const char* APP_ID = "aitranslator.singleinstance.v0.1.1";

static bool sendToRunningInstance(const QString& command)
{
    QLocalSocket sock;
    sock.connectToServer(APP_ID, QIODevice::WriteOnly);
    if (!sock.waitForConnected(150))
        return false;

    QByteArray data = command.toUtf8();
    data.append('\n');
    sock.write(data);
    sock.flush();
    sock.waitForBytesWritten(150);
    sock.disconnectFromServer();
    return true;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setQuitOnLastWindowClosed(false);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "aitranslator_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    a.setOrganizationName( APPLICATION_COMPANY );
    a.setApplicationName( APPLICATION_NAME );


    QCommandLineParser p;
    p.setApplicationDescription("AI Translator");
    p.addHelpOption();
    p.addVersionOption();

    QCommandLineOption optShow("show", "Show settings window");
    p.addOption(optShow);


    p.process(a);

    QString cmd = "show";

    if (sendToRunningInstance(cmd)) {
        return 0;
    }

    auto* server = new QLocalServer(&a);

    if (!server->listen(APP_ID)) {
        QLocalServer::removeServer(APP_ID);
        server->listen(APP_ID);
    }

    MainWindow w;

    QObject::connect(server, &QLocalServer::newConnection, &w, [&](){
        while (auto* client = server->nextPendingConnection()) {
            QObject::connect(client, &QLocalSocket::readyRead, &w, [client, &w](){
                const QByteArray data = client->readAll();
                const QString line = QString::fromUtf8(data).trimmed();

                if (line == "scr") {
                    //w.startImageGrab();
                } else {
                    w.show();
                    w.raise();
                    w.activateWindow();
                }
            });
            QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
        }
    });




   /* if (cmd == "scr")
        //w.startImageGrab();
    else*/
        w.hide();

    //w.show();
    return a.exec();


    QApplication::setStyle("fusion");
    w.show();
    return QCoreApplication::exec();
}

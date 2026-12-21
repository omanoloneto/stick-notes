#include "Notebook.h"
#include "Language.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("sticky-notes");
    app.setApplicationDisplayName("Sticky Notes");
    app.setDesktopFileName("co.akari.StickyNotes");
    app.setApplicationVersion(STICKY_VERSION);
    app.setWindowIcon(QIcon(":/sticky-notes.png"));
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser options;
    options.addHelpOption();
    options.addVersionOption();
    options.addOption({"new", label("Create a note", "Criar uma nota")});
    options.process(app);
    const bool create = options.isSet("new");

    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        QMessageBox::critical(nullptr, "Sticky Notes",
            label("Cannot create the data directory.", "Não foi possível criar a pasta de dados.")
            + "\n" + directory);
        return 1;
    }
    // One writer per profile, even when the desktop launcher is used repeatedly.
    QLockFile lock(directory + "/notes.lock");
    lock.setStaleLockTime(0);
    const QString endpoint = "co.akari.StickyNotes-" + QString::number(qHash(directory, 0), 16);
    if (!lock.tryLock()) {
        QLocalSocket client;
        client.connectToServer(endpoint);
        if (client.waitForConnected(1500)) {
            client.write(create ? "N" : "S", 1);
            if (client.waitForBytesWritten(1500)) return 0;
        }
        QMessageBox::warning(nullptr, "Sticky Notes",
            label("Cannot open the notes. Check whether another instance is running.",
                  "Não foi possível abrir as notas. Verifique se o aplicativo já está aberto."));
        return 1;
    }

    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(endpoint);
    if (!server.listen(endpoint)) {
        QMessageBox::critical(nullptr, "Sticky Notes", server.errorString());
        return 1;
    }
    Notebook notebook(directory);
    if (!notebook.start(create)) return 1;
    QObject::connect(&server, &QLocalServer::newConnection, &notebook, [&] {
        while (auto *peer = server.nextPendingConnection()) {
            QObject::connect(peer, &QLocalSocket::disconnected, peer, &QObject::deleteLater);
            auto receive = [&notebook, peer] {
                const auto command = peer->read(1);
                if (command == "N" || command == "S") notebook.activate(command == "N");
                peer->disconnectFromServer();
            };
            if (peer->bytesAvailable()) receive();
            else QObject::connect(peer, &QLocalSocket::readyRead, &notebook, receive);
        }
    });
    return app.exec();
}

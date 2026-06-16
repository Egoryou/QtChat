#include "ChatServer.h"
#include "Database.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDebug>
#include <QHostAddress>

/**
 * @brief Точка входа серверного приложения QtChat.
 *
 * Разбирает параметры запуска, подключается к PostgreSQL и начинает слушать TCP-порт.
 */
int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription("QtChat server");
    parser.addHelpOption();

    parser.addOption({"listen-port", "TCP port for chat clients.", "port", "5555"});
    parser.addOption({"db-host", "PostgreSQL host.", "host", "127.0.0.1"});
    parser.addOption({"db-port", "PostgreSQL port.", "port", "5432"});
    parser.addOption({"db-name", "PostgreSQL database name.", "name", "qt_chat"});
    parser.addOption({"db-user", "PostgreSQL user.", "user", "qt_chat_user"});
    parser.addOption({"db-password", "PostgreSQL password.", "password", ""});
    parser.process(app);

    bool listenPortOk = false;
    bool dbPortOk = false;
    const int listenPort = parser.value("listen-port").toInt(&listenPortOk);
    const int dbPort = parser.value("db-port").toInt(&dbPortOk);

    if (!listenPortOk || !dbPortOk || listenPort <= 0 || listenPort > 65535 || dbPort <= 0 || dbPort > 65535) {
        qCritical() << "Порт должен быть от 1 до 65535";
        return 1;
    }

    Database db;

    if (!db.connect(parser.value("db-host"), dbPort, parser.value("db-name"),parser.value("db-user"), parser.value("db-password"))) {
        qCritical() << "Ошибка подключения к базе данных";
        return 1;
    }

    ChatServer server(&db);

    if (!server.listen(QHostAddress::Any, static_cast<quint16>(listenPort))) {
        qCritical() << "Сервер не смог начать слушать порт";
        return 1;
    }

    qInfo() << "Сервер запущен на порту" << listenPort;

    return app.exec();
}

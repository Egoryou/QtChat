#include "LoginWindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>

/**
 * @brief Точка входа клиентского приложения QtChat.
 *
 * Разбирает параметры командной строки, проверяет порт сервера и открывает окно входа.
 */
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription("QtChat client");
    parser.addHelpOption();

    QCommandLineOption hostOption("host", "Server host.", "host", "127.0.0.1");
    QCommandLineOption portOption("port", "Server port.", "port", "5555");
    parser.addOption(hostOption);
    parser.addOption(portOption);
    parser.process(app);

    bool portOk = false;
    const int port = parser.value(portOption).toInt(&portOk);

    if (!portOk || port < 1 || port > 65535) {
        QMessageBox::critical(nullptr, "Ошибка запуска", "Порт должен быть числом от 1 до 65535");
        return 1;
    }

    LoginWindow window(parser.value(hostOption), static_cast<quint16>(port));
    window.show();

    return app.exec();
}

#include "ClientConnection.h"
#include "ChatRules.h"
#include "IDatabase.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

QHash<QString, int> ClientConnection::s_tokens;

ClientConnection::ClientConnection(IDatabase* db, QObject* parent): QObject(parent), m_db(db) {
    connect(&m_socket, &QTcpSocket::readyRead, this, &ClientConnection::onReadyRead);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ClientConnection::onDisconnected);
}

void ClientConnection::setSocketDescriptor(qintptr descriptor) {
    m_socket.setSocketDescriptor(descriptor);
}

void ClientConnection::onReadyRead() {
    m_buffer += m_socket.readAll();

    while (m_buffer.contains('\n')) {
        int index = m_buffer.indexOf('\n');
        QByteArray line = m_buffer.left(index).trimmed();
        m_buffer.remove(0, index + 1);

        if (!line.isEmpty()) {
            processLine(line);
        }
    }
}

void ClientConnection::onDisconnected() {
    emit disconnected(this);
}

void ClientConnection::processLine(const QByteArray& line) {
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(line, &error);

    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        sendJson({{"ok", false}, {"error", "Некорректный JSON"}});
        return;
    }

    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "register") {
        handleRegister(obj);
    } else if (type == "login") {
        handleLogin(obj);
    } else if (type == "open_chat") {
        handleOpenChat(obj);
    } else if (type == "send_message") {
        handleSendMessage(obj);
    } else if (type == "get_messages") {
        handleGetMessages(obj);
    } else {
        sendJson({{"ok", false}, {"error", "Неизвестный тип запроса"}});
    }
}

void ClientConnection::sendJson(const QJsonObject& obj) {
    QJsonDocument doc(obj);
    m_socket.write(doc.toJson(QJsonDocument::Compact));
    m_socket.write("\n");
    m_socket.flush();
}

QString ClientConnection::createToken(int userId) const {
    QString token = QUuid::createUuid().toString(QUuid::WithoutBraces);
    s_tokens[token] = userId;
    return token;
}

std::optional<int> ClientConnection::userIdByToken(const QString& token) const {
    if (!s_tokens.contains(token)) {
        return std::nullopt;
    }

    return s_tokens[token];
}

void ClientConnection::handleRegister(const QJsonObject& obj) {
    QString username;
    QString password;

    try {
        username = ChatRules::requireValidUsername(obj["username"].toString());
        password = obj["password"].toString();
        ChatRules::requireValidPassword(password);
    } catch (const std::exception& error) {
        sendJson({{"type", "register_result"},
                  {"ok", false},
                  {"error", QString::fromStdString(error.what())}});
        return;
    }

    bool ok = m_db->registerUser(username, password);

    sendJson({{"type", "register_result"}, {"ok", ok}, {"error", ok ? "" : "Не удалось зарегистрироваться"}});
}

void ClientConnection::handleLogin(const QJsonObject& obj) {
    QString username;
    QString password;

    try {
        username = ChatRules::requireValidUsername(obj["username"].toString());
        password = obj["password"].toString();
        ChatRules::requireValidPassword(password);
    } catch (const std::exception& error) {
        sendJson({{"type", "login_result"},
                  {"ok", false},
                  {"error", QString::fromStdString(error.what())}});
        return;
    }

    auto userId = m_db->loginUser(username, password);

    if (!userId.has_value()) {
        sendJson(
            {{"type", "login_result"}, {"ok", false}, {"error", "Неверный логин или пароль"}});
        return;
    }

    QString token = createToken(*userId);

    sendJson({{"type", "login_result"}, {"ok", true}, {"token", token}});
}

void ClientConnection::handleOpenChat(const QJsonObject& obj) {
    QString token = obj["token"].toString();
    QString withUsername;

    auto currentUserId = userIdByToken(token);

    if (!currentUserId.has_value()) {
        sendJson({{"type", "open_chat_result"}, {"ok", false}, {"error", "Требуется авторизация"}});
        return;
    }

    try {
        withUsername = ChatRules::requireValidUsername(obj["with"].toString());
    } catch (const std::exception& error) {
        sendJson({{"type", "open_chat_result"},
                  {"ok", false},
                  {"error", QString::fromStdString(error.what())}});
        return;
    }

    auto otherUserId = m_db->findUserId(withUsername);

    if (!otherUserId.has_value()) {
        sendJson({{"type", "open_chat_result"}, {"ok", false}, {"error", "Пользователь не найден"}});
        return;
    }

    auto chatId = m_db->getOrCreateChat(*currentUserId, *otherUserId);

    if (!chatId.has_value()) {
        sendJson({{"type", "open_chat_result"}, {"ok", false}, {"error", "Не удалось открыть чат"}});
        return;
    }

    sendJson({{"type", "open_chat_result"}, {"ok", true}, {"chat_id", *chatId}});
}

void ClientConnection::handleSendMessage(const QJsonObject& obj) {
    QString token = obj["token"].toString();
    int chatId = obj["chat_id"].toInt();
    QString text;

    auto userId = userIdByToken(token);

    if (!userId.has_value()) {
        sendJson({{"type", "send_message_result"}, {"ok", false}, {"error", "Требуется авторизация"}});
        return;
    }

    try {
        text = ChatRules::requireValidMessageText(obj["text"].toString());
    } catch (const std::exception& error) {
        sendJson({{"type", "send_message_result"},
                  {"ok", false},
                  {"error", QString::fromStdString(error.what())}});
        return;
    }

    bool ok = m_db->saveMessage(chatId, *userId, text);

    sendJson(
        {{"type", "send_message_result"}, {"ok", ok}, {"error", ok ? "" : "Не удалось отправить сообщение"}});
}

void ClientConnection::handleGetMessages(const QJsonObject& obj) {
    QString token = obj["token"].toString();
    int chatId = obj["chat_id"].toInt();
    int afterId = obj["after_id"].toInt();

    auto userId = userIdByToken(token);

    if (!userId.has_value() || !m_db->userInChat(*userId, chatId)) {
        sendJson({{"type", "messages"}, {"ok", false}, {"error", "Требуется авторизация"}});
        return;
    }

    QJsonArray messages = m_db->getMessages(chatId, afterId);

    sendJson({{"type", "messages"}, {"ok", true}, {"messages", messages}});
}

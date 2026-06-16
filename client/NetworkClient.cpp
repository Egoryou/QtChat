#include "NetworkClient.h"

#include <QJsonDocument>
#include <QJsonObject>

NetworkClient::NetworkClient(QObject* parent) : QObject(parent) {
    connect(&m_socket, &QTcpSocket::connected, this, &NetworkClient::connected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &NetworkClient::onSocketError);
}

void NetworkClient::connectToServer(const QString& host, quint16 port) {
    m_socket.connectToHost(host, port);
}

void NetworkClient::registerUser(const QString& username, const QString& password) {
    sendJson({{"type", "register"}, {"username", username}, {"password", password}});
}

void NetworkClient::login(const QString& username, const QString& password) {
    sendJson({{"type", "login"}, {"username", username}, {"password", password}});
}

void NetworkClient::openChat(const QString& otherUsername) {
    sendJson({{"type", "open_chat"}, {"token", m_token}, {"with", otherUsername}});
}

void NetworkClient::sendMessage(const QString& text) {
    if (m_chatId < 0) {
        return;
    }

    sendJson({{"type", "send_message"}, {"token", m_token}, {"chat_id", m_chatId}, {"text", text}});

    requestMessages();
}

void NetworkClient::requestMessages() {
    if (m_chatId < 0) {
        return;
    }

    sendJson({{"type", "get_messages"},
              {"token", m_token},
              {"chat_id", m_chatId},
              {"after_id", m_lastMessageId}});
}

bool NetworkClient::isLoggedIn() const {
    return !m_token.isEmpty();
}

int NetworkClient::chatId() const {
    return m_chatId;
}

void NetworkClient::sendJson(const QJsonObject& obj) {
    QJsonDocument doc(obj);
    m_socket.write(doc.toJson(QJsonDocument::Compact));
    m_socket.write("\n");
    m_socket.flush();
}

void NetworkClient::onReadyRead() {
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

void NetworkClient::processLine(const QByteArray& line) {
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        emit errorOccurred("Invalid server response");
        return;
    }

    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "register_result") {
        emit registerResult(obj["ok"].toBool(), obj["error"].toString());
    } else if (type == "login_result") {
        bool ok = obj["ok"].toBool();

        if (ok) {
            m_token = obj["token"].toString();
        }

        emit loginResult(ok, obj["error"].toString());
    } else if (type == "open_chat_result") {
        bool ok = obj["ok"].toBool();

        if (ok) {
            m_chatId = obj["chat_id"].toInt();
            m_lastMessageId = 0;
        }

        emit chatOpened(ok, obj["error"].toString());
    } else if (type == "messages") {
        if (!obj["ok"].toBool()) {
            emit errorOccurred(obj["error"].toString());
            return;
        }

        QJsonArray messages = obj["messages"].toArray();

        for (const QJsonValue& value : messages) {
            QJsonObject msg = value.toObject();
            int id = msg["id"].toInt();

            if (id > m_lastMessageId) {
                m_lastMessageId = id;
            }
        }

        emit messagesReceived(messages);
    }
}

void NetworkClient::onSocketError(QAbstractSocket::SocketError) {
    emit errorOccurred(m_socket.errorString());
}

#include "Database.h"
#include "ChatRules.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

Database::Database(QObject* parent) : QObject(parent) {}

bool Database::connect(const QString& host, int port, const QString& dbName, const QString& user, const QString& password) {
    m_db = QSqlDatabase::addDatabase("QPSQL");
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(dbName);
    m_db.setUserName(user);
    m_db.setPassword(password);

    if (!m_db.open()) {
        qWarning() << m_db.lastError().text();
        return false;
    }

    return true;
}

QString Database::makeSalt() const {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString Database::hashPassword(const QString& password, const QString& salt) const {
    QByteArray data = (password + salt).toUtf8();

    QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha256);

    return hash.toHex();
}

bool Database::registerUser(const QString& username, const QString& password) {
    if (!ChatRules::isValidUsername(username) || !ChatRules::isValidPassword(password)) {
        return false;
    }

    QString salt = makeSalt();
    QString passwordHash = hashPassword(password, salt);

    QSqlQuery query;
    query.prepare("INSERT INTO users(username, password_hash, salt) "
                  "VALUES(:username, :password_hash, :salt)");

    query.bindValue(":username", username);
    query.bindValue(":password_hash", passwordHash);
    query.bindValue(":salt", salt);

    if (!query.exec()) {
        qWarning() << "registerUser:" << query.lastError().text();
        return false;
    }

    return true;
}

std::optional<int> Database::loginUser(const QString& username, const QString& password) {
    QSqlQuery query;
    query.prepare("SELECT id, password_hash, salt "
                  "FROM users "
                  "WHERE username = :username");

    query.bindValue(":username", username);

    if (!query.exec()) {
        qWarning() << "loginUser:" << query.lastError().text();
        return std::nullopt;
    }

    if (!query.next()) {
        return std::nullopt;
    }

    int userId = query.value("id").toInt();
    QString storedHash = query.value("password_hash").toString();
    QString salt = query.value("salt").toString();

    QString candidateHash = hashPassword(password, salt);

    if (candidateHash != storedHash) {
        return std::nullopt;
    }

    return userId;
}

std::optional<int> Database::findUserId(const QString& username) {
    QSqlQuery query;
    query.prepare("SELECT id FROM users WHERE username = :username");
    query.bindValue(":username", username);

    if (!query.exec()) {
        qWarning() << "findUserId:" << query.lastError().text();
        return std::nullopt;
    }

    if (!query.next()) {
        return std::nullopt;
    }

    return query.value("id").toInt();
}

QString Database::usernameById(int userId) {
    QSqlQuery query;
    query.prepare("SELECT username FROM users WHERE id = :id");
    query.bindValue(":id", userId);

    if (!query.exec() || !query.next()) {
        return {};
    }

    return query.value("username").toString();
}

std::optional<int> Database::getOrCreateChat(int userA, int userB) {
    if (userA == userB) {
        return std::nullopt;
    }

    int u1 = qMin(userA, userB);
    int u2 = qMax(userA, userB);

    {
        QSqlQuery query;
        query.prepare("SELECT id FROM chats "
                      "WHERE user1_id = :u1 AND user2_id = :u2");

        query.bindValue(":u1", u1);
        query.bindValue(":u2", u2);

        if (!query.exec()) {
            qWarning() << "get chat:" << query.lastError().text();
            return std::nullopt;
        }

        if (query.next()) {
            return query.value("id").toInt();
        }
    }

    {
        QSqlQuery query;
        query.prepare("INSERT INTO chats(user1_id, user2_id) "
                      "VALUES(:u1, :u2) "
                      "RETURNING id");

        query.bindValue(":u1", u1);
        query.bindValue(":u2", u2);

        if (!query.exec()) {
            qWarning() << "create chat:" << query.lastError().text();
            return std::nullopt;
        }

        if (query.next()) {
            return query.value("id").toInt();
        }
    }

    return std::nullopt;
}

bool Database::saveMessage(int chatId, int senderId, const QString& text) {
    if (ChatRules::normalizeMessageText(text).isEmpty()) {
        return false;
    }

    if (!userInChat(senderId, chatId)) {
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO messages(chat_id, sender_id, text) "
                  "VALUES(:chat_id, :sender_id, :text)");

    query.bindValue(":chat_id", chatId);
    query.bindValue(":sender_id", senderId);
    query.bindValue(":text", text);

    if (!query.exec()) {
        qWarning() << "saveMessage:" << query.lastError().text();
        return false;
    }

    return true;
}

QJsonArray Database::getMessages(int chatId, int afterId) {
    QJsonArray array;

    QSqlQuery query;
    query.prepare("SELECT m.id, m.text, m.created_at, u.username "
                  "FROM messages m "
                  "JOIN users u ON u.id = m.sender_id "
                  "WHERE m.chat_id = :chat_id AND m.id > :after_id "
                  "ORDER BY m.id ASC");

    query.bindValue(":chat_id", chatId);
    query.bindValue(":after_id", afterId);

    if (!query.exec()) {
        qWarning() << "getMessages:" << query.lastError().text();
        return array;
    }

    while (query.next()) {
        QJsonObject obj;
        obj["id"] = query.value("id").toInt();
        obj["sender"] = query.value("username").toString();
        obj["text"] = query.value("text").toString();
        obj["created_at"] = query.value("created_at").toDateTime().toString(Qt::ISODate);

        array.append(obj);
    }

    return array;
}

bool Database::userInChat(int userId, int chatId) {
    QSqlQuery query;
    query.prepare("SELECT id FROM chats "
                  "WHERE id = :chat_id "
                  "AND (user1_id = :user_id OR user2_id = :user_id)");

    query.bindValue(":chat_id", chatId);
    query.bindValue(":user_id", userId);

    if (!query.exec()) {
        qWarning() << "userInChat:" << query.lastError().text();
        return false;
    }

    return query.next();
}

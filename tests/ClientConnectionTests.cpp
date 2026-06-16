#include "ClientConnection.h"
#include "IDatabase.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>
#include <memory>

class MockDatabase : public IDatabase {
  public:
    bool registerReturn = true;
    std::optional<int> loginReturn;
    std::optional<int> findUserReturn;
    std::optional<int> chatReturn;
    bool saveMessageReturn = true;
    bool userInChatReturn = true;
    QJsonArray messagesReturn;

    int registerCalls = 0;
    int loginCalls = 0;
    int findUserCalls = 0;
    int getOrCreateChatCalls = 0;
    int saveMessageCalls = 0;
    int getMessagesCalls = 0;
    int userInChatCalls = 0;

    QString lastUsername;
    QString lastPassword;
    int lastUserA = -1;
    int lastUserB = -1;
    int lastChatId = -1;
    int lastSenderId = -1;
    QString lastMessageText;
    int lastAfterId = -1;

    bool registerUser(const QString& username, const QString& password) override {
        ++registerCalls;
        lastUsername = username;
        lastPassword = password;
        return registerReturn;
    }

    std::optional<int> loginUser(const QString& username, const QString& password) override {
        ++loginCalls;
        lastUsername = username;
        lastPassword = password;
        return loginReturn;
    }

    std::optional<int> findUserId(const QString& username) override {
        ++findUserCalls;
        lastUsername = username;
        return findUserReturn;
    }

    QString usernameById(int userId) override {
        Q_UNUSED(userId);
        return {};
    }

    std::optional<int> getOrCreateChat(int userA, int userB) override {
        ++getOrCreateChatCalls;
        lastUserA = userA;
        lastUserB = userB;
        return chatReturn;
    }

    bool saveMessage(int chatId, int senderId, const QString& text) override {
        ++saveMessageCalls;
        lastChatId = chatId;
        lastSenderId = senderId;
        lastMessageText = text;
        return saveMessageReturn;
    }

    QJsonArray getMessages(int chatId, int afterId) override {
        ++getMessagesCalls;
        lastChatId = chatId;
        lastAfterId = afterId;
        return messagesReturn;
    }

    bool userInChat(int userId, int chatId) override {
        ++userInChatCalls;
        lastSenderId = userId;
        lastChatId = chatId;
        return userInChatReturn;
    }
};

class TestServer : public QTcpServer {
  public:
    explicit TestServer(IDatabase* db) : m_db(db) {}

    std::unique_ptr<ClientConnection> connection;

  protected:
    void incomingConnection(qintptr socketDescriptor) override {
        connection = std::make_unique<ClientConnection>(m_db);
        connection->setSocketDescriptor(socketDescriptor);
    }

  private:
    IDatabase* m_db;
};

class ClientConnectionTests : public QObject {
    Q_OBJECT

  private slots:
    void registerRequestCallsDatabaseWithNormalizedUsername();
    void invalidRegisterRequestDoesNotCallDatabase();
    void loginRequestCallsDatabaseAndReturnsToken();
    void openChatCallsUserLookupAndChatCreation();
    void sendMessageCallsDatabaseWithNormalizedText();
    void getMessagesChecksMembershipBeforeFetching();

  private:
    std::optional<QJsonObject> readResponse(QTcpSocket& socket);
    void sendRequest(QTcpSocket& socket, const QJsonObject& request);
    QString loginAndReadToken(QTcpSocket& socket, MockDatabase& db, int userId);
};

std::optional<QJsonObject> ClientConnectionTests::readResponse(QTcpSocket& socket) {
    QElapsedTimer timer;
    timer.start();

    while (!socket.canReadLine() && timer.elapsed() < 1000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        socket.waitForReadyRead(50);
    }

    if (!socket.canReadLine()) {
        return std::nullopt;
    }

    const QByteArray line = socket.readLine().trimmed();
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &error);

    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        return std::nullopt;
    }

    return doc.object();
}

void ClientConnectionTests::sendRequest(QTcpSocket& socket, const QJsonObject& request) {
    socket.write(QJsonDocument(request).toJson(QJsonDocument::Compact));
    socket.write("\n");
    socket.flush();
}

QString ClientConnectionTests::loginAndReadToken(QTcpSocket& socket, MockDatabase& db, int userId) {
    db.loginReturn = userId;
    sendRequest(socket, {{"type", "login"}, {"username", "alice"}, {"password", "12345"}});

    const auto response = readResponse(socket);
    if (!response.has_value()) {
        return {};
    }

    return response->value("token").toString();
}

void ClientConnectionTests::registerRequestCallsDatabaseWithNormalizedUsername() {
    MockDatabase db;
    TestServer server(&db);
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, server.serverPort());
    QVERIFY(socket.waitForConnected());
    QTRY_VERIFY(server.connection != nullptr);

    sendRequest(socket,
                {{"type", "register"}, {"username", "  alice  "}, {"password", "12345"}});

    const auto response = readResponse(socket);
    QVERIFY(response.has_value());
    QCOMPARE(db.registerCalls, 1);
    QCOMPARE(db.lastUsername, QString("alice"));
    QCOMPARE(db.lastPassword, QString("12345"));
    QCOMPARE(response->value("type").toString(), QString("register_result"));
    QVERIFY(response->value("ok").toBool());
}

void ClientConnectionTests::invalidRegisterRequestDoesNotCallDatabase() {
    MockDatabase db;
    TestServer server(&db);
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, server.serverPort());
    QVERIFY(socket.waitForConnected());
    QTRY_VERIFY(server.connection != nullptr);

    sendRequest(socket,
                {{"type", "register"}, {"username", "bad/name"}, {"password", "12345"}});

    const auto response = readResponse(socket);
    QVERIFY(response.has_value());
    QCOMPARE(db.registerCalls, 0);
    QCOMPARE(response->value("type").toString(), QString("register_result"));
    QVERIFY(!response->value("ok").toBool());
}

void ClientConnectionTests::loginRequestCallsDatabaseAndReturnsToken() {
    MockDatabase db;
    db.loginReturn = 42;
    TestServer server(&db);
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, server.serverPort());
    QVERIFY(socket.waitForConnected());
    QTRY_VERIFY(server.connection != nullptr);

    sendRequest(socket, {{"type", "login"}, {"username", "alice"}, {"password", "12345"}});

    const auto response = readResponse(socket);
    QVERIFY(response.has_value());
    QCOMPARE(db.loginCalls, 1);
    QCOMPARE(db.lastUsername, QString("alice"));
    QCOMPARE(db.lastPassword, QString("12345"));
    QCOMPARE(response->value("type").toString(), QString("login_result"));
    QVERIFY(response->value("ok").toBool());
    QVERIFY(!response->value("token").toString().isEmpty());
}

void ClientConnectionTests::openChatCallsUserLookupAndChatCreation() {
    MockDatabase db;
    db.findUserReturn = 7;
    db.chatReturn = 100;
    TestServer server(&db);
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, server.serverPort());
    QVERIFY(socket.waitForConnected());
    QTRY_VERIFY(server.connection != nullptr);

    const QString token = loginAndReadToken(socket, db, 5);
    QVERIFY(!token.isEmpty());
    sendRequest(socket, {{"type", "open_chat"}, {"token", token}, {"with", "  bob  "}});

    const auto response = readResponse(socket);
    QVERIFY(response.has_value());
    QCOMPARE(db.findUserCalls, 1);
    QCOMPARE(db.getOrCreateChatCalls, 1);
    QCOMPARE(db.lastUsername, QString("bob"));
    QCOMPARE(db.lastUserA, 5);
    QCOMPARE(db.lastUserB, 7);
    QCOMPARE(response->value("type").toString(), QString("open_chat_result"));
    QVERIFY(response->value("ok").toBool());
    QCOMPARE(response->value("chat_id").toInt(), 100);
}

void ClientConnectionTests::sendMessageCallsDatabaseWithNormalizedText() {
    MockDatabase db;
    TestServer server(&db);
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, server.serverPort());
    QVERIFY(socket.waitForConnected());
    QTRY_VERIFY(server.connection != nullptr);

    const QString token = loginAndReadToken(socket, db, 9);
    QVERIFY(!token.isEmpty());
    sendRequest(socket,
                {{"type", "send_message"},
                 {"token", token},
                 {"chat_id", 33},
                 {"text", "  hello\nQt\rchat  "}});

    const auto response = readResponse(socket);
    QVERIFY(response.has_value());
    QCOMPARE(db.saveMessageCalls, 1);
    QCOMPARE(db.lastChatId, 33);
    QCOMPARE(db.lastSenderId, 9);
    QCOMPARE(db.lastMessageText, QString("hello Qt chat"));
    QCOMPARE(response->value("type").toString(), QString("send_message_result"));
    QVERIFY(response->value("ok").toBool());
}

void ClientConnectionTests::getMessagesChecksMembershipBeforeFetching() {
    MockDatabase db;
    QJsonObject message;
    message["id"] = 11;
    message["text"] = "hello";
    db.messagesReturn.append(message);
    TestServer server(&db);
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, server.serverPort());
    QVERIFY(socket.waitForConnected());
    QTRY_VERIFY(server.connection != nullptr);

    const QString token = loginAndReadToken(socket, db, 12);
    QVERIFY(!token.isEmpty());
    sendRequest(socket,
                {{"type", "get_messages"}, {"token", token}, {"chat_id", 44}, {"after_id", 10}});

    const auto response = readResponse(socket);
    QVERIFY(response.has_value());
    QCOMPARE(db.userInChatCalls, 1);
    QCOMPARE(db.getMessagesCalls, 1);
    QCOMPARE(db.lastSenderId, 12);
    QCOMPARE(db.lastChatId, 44);
    QCOMPARE(db.lastAfterId, 10);
    QCOMPARE(response->value("type").toString(), QString("messages"));
    QVERIFY(response->value("ok").toBool());
    QCOMPARE(response->value("messages").toArray().size(), 1);
}

QTEST_MAIN(ClientConnectionTests)
#include "ClientConnectionTests.moc"

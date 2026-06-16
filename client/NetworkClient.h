#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>

/**
 * @brief Сетевой клиент для обмена JSON-сообщениями с сервером.
 *
 * Класс инкапсулирует TCP-соединение, регистрацию, вход, открытие чата,
 * отправку сообщений и периодический запрос истории сообщений.
 */
class NetworkClient : public QObject {
    Q_OBJECT

  public:
    /**
     * @brief Создаёт сетевой клиент и подключает обработчики сигналов сокета.
     * @param parent Родительский QObject для управления временем жизни.
     */
    explicit NetworkClient(QObject* parent = nullptr);

    /**
     * @brief Подключается к серверу чата.
     */
    void connectToServer(const QString& host, quint16 port);

    /**
     * @brief Отправляет запрос регистрации.
     */
    void registerUser(const QString& username, const QString& password);

    /**
     * @brief Отправляет запрос входа.
     */
    void login(const QString& username, const QString& password);

    /**
     * @brief Открывает личный чат с указанным пользователем.
     */
    void openChat(const QString& otherUsername);

    /**
     * @brief Отправляет сообщение в текущий чат.
     */
    void sendMessage(const QString& text);

    /**
     * @brief Запрашивает новые сообщения текущего чата.
     */
    void requestMessages();

    /**
     * @brief Проверяет, получен ли токен авторизации.
     */
    bool isLoggedIn() const;

    /**
     * @brief Возвращает идентификатор текущего открытого чата.
     */
    int chatId() const;

  signals:
    /**
     * @brief Испускается после успешного TCP-подключения к серверу.
     */
    void connected();

    /**
     * @brief Сообщает об ошибке сети или некорректном ответе сервера.
     * @param error Текст ошибки для отображения пользователю.
     */
    void errorOccurred(const QString& error);

    /**
     * @brief Сообщает результат регистрации пользователя.
     */
    void registerResult(bool ok, const QString& error);

    /**
     * @brief Сообщает результат входа пользователя.
     */
    void loginResult(bool ok, const QString& error);

    /**
     * @brief Сообщает результат открытия личного чата.
     */
    void chatOpened(bool ok, const QString& error);

    /**
     * @brief Передаёт новые сообщения, полученные от сервера.
     */
    void messagesReceived(const QJsonArray& messages);

  private slots:
    /**
     * @brief Читает накопленные строки JSON из TCP-сокета.
     */
    void onReadyRead();

    /**
     * @brief Преобразует ошибку сокета в сигнал errorOccurred().
     */
    void onSocketError(QAbstractSocket::SocketError error);

  private:
    QTcpSocket m_socket;
    QByteArray m_buffer;

    QString m_token;
    int m_chatId = -1;
    int m_lastMessageId = 0;

    /**
     * @brief Отправляет JSON-объект серверу в построчном формате.
     */
    void sendJson(const QJsonObject& obj);

    /**
     * @brief Обрабатывает одну строку JSON, полученную от сервера.
     */
    void processLine(const QByteArray& line);
};

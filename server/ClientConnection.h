#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>
#include <optional>

class IDatabase;

/**
 * @brief Обрабатывает одно TCP-подключение клиента.
 *
 * Принимает JSON-запросы построчно, проверяет входные данные, вызывает методы
 * IDatabase и отправляет клиенту JSON-ответы. Один объект соответствует одному
 * подключённому клиенту.
 */
class ClientConnection : public QObject {
    Q_OBJECT

  public:
    /**
     * @brief Создаёт обработчик клиентского подключения.
     * @param db Интерфейс базы данных, через который выполняются операции чата.
     * @param parent Родительский QObject.
     */
    explicit ClientConnection(IDatabase* db, QObject* parent = nullptr);

    /**
     * @brief Привязывает объект к уже принятому сокету.
     */
    void setSocketDescriptor(qintptr descriptor);

  signals:
    void disconnected(ClientConnection* connection);

  private slots:
    /**
     * @brief Читает строки JSON из сокета и передаёт их в processLine().
     */
    void onReadyRead();

    /**
     * @brief Удаляет объект подключения после отключения клиента.
     */
    void onDisconnected();

  private:
    QTcpSocket m_socket;
    IDatabase* m_db;
    QByteArray m_buffer;

    static QHash<QString, int> s_tokens;

    /**
     * @brief Разбирает одну JSON-команду клиента и выбирает нужный обработчик.
     */
    void processLine(const QByteArray& line);

    /**
     * @brief Отправляет клиенту JSON-ответ с завершающим переводом строки.
     */
    void sendJson(const QJsonObject& obj);

    /**
     * @brief Создаёт авторизационный токен и связывает его с пользователем.
     */
    QString createToken(int userId) const;

    /**
     * @brief Возвращает пользователя, связанного с токеном.
     */
    std::optional<int> userIdByToken(const QString& token) const;

    /**
     * @brief Обрабатывает команду регистрации пользователя.
     */
    void handleRegister(const QJsonObject& obj);

    /**
     * @brief Обрабатывает команду входа пользователя.
     */
    void handleLogin(const QJsonObject& obj);

    /**
     * @brief Обрабатывает команду открытия личного чата.
     */
    void handleOpenChat(const QJsonObject& obj);

    /**
     * @brief Обрабатывает команду отправки сообщения.
     */
    void handleSendMessage(const QJsonObject& obj);

    /**
     * @brief Обрабатывает команду получения сообщений.
     */
    void handleGetMessages(const QJsonObject& obj);
};

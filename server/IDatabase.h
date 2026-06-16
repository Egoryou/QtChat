#pragma once

#include <QJsonArray>
#include <QString>

#include <optional>

/**
 * @brief Интерфейс доступа к данным чата.
 *
 * Используется серверной логикой для работы с пользователями, чатами и сообщениями.
 * Благодаря этому интерфейсу обработчики запросов можно тестировать с mock-реализацией
 * без подключения к настоящей PostgreSQL.
 */
class IDatabase {
  public:
    /**
     * @brief Виртуальный деструктор для корректного удаления реализаций через интерфейс.
     */
    virtual ~IDatabase() = default;

    /**
     * @brief Регистрирует нового пользователя.
     */
    virtual bool registerUser(const QString& username, const QString& password) = 0;

    /**
     * @brief Проверяет логин и пароль пользователя.
     * @return Идентификатор пользователя или std::nullopt, если вход невозможен.
     */
    virtual std::optional<int> loginUser(const QString& username, const QString& password) = 0;

    /**
     * @brief Ищет пользователя по имени.
     */
    virtual std::optional<int> findUserId(const QString& username) = 0;

    /**
     * @brief Возвращает имя пользователя по его идентификатору.
     */
    virtual QString usernameById(int userId) = 0;

    /**
     * @brief Возвращает существующий личный чат или создаёт новый.
     */
    virtual std::optional<int> getOrCreateChat(int userA, int userB) = 0;

    /**
     * @brief Сохраняет сообщение в чате.
     */
    virtual bool saveMessage(int chatId, int senderId, const QString& text) = 0;

    /**
     * @brief Возвращает сообщения чата с идентификатором больше afterId.
     */
    virtual QJsonArray getMessages(int chatId, int afterId) = 0;

    /**
     * @brief Проверяет, состоит ли пользователь в указанном чате.
     */
    virtual bool userInChat(int userId, int chatId) = 0;
};

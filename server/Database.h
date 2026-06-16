#pragma once

#include <QJsonArray>
#include "IDatabase.h"
#include <QObject>
#include <QSqlDatabase>
#include <optional>

/**
 * @brief Реальная PostgreSQL-реализация хранилища чата.
 *
 * Класс отвечает за подключение к базе данных, регистрацию и авторизацию
 * пользователей, создание личных чатов, сохранение сообщений и чтение истории.
 */
class Database : public QObject, public IDatabase {
    Q_OBJECT

  public:
    /**
     * @brief Создаёт объект доступа к PostgreSQL.
     * @param parent Родительский QObject.
     */
    explicit Database(QObject* parent = nullptr);

    /**
     * @brief Подключается к PostgreSQL с параметрами командной строки.
     */
    bool connect(const QString& host, int port, const QString& dbName, const QString& user,
                 const QString& password);

    /**
     * @brief Создаёт пользователя с хешированным паролем и индивидуальной солью.
     */
    bool registerUser(const QString& username, const QString& password) override;

    /**
     * @brief Проверяет пароль пользователя и возвращает его идентификатор.
     */
    std::optional<int> loginUser(const QString& username, const QString& password) override;

    /**
     * @brief Ищет идентификатор пользователя по имени.
     */
    std::optional<int> findUserId(const QString& username) override;

    /**
     * @brief Возвращает имя пользователя по идентификатору.
     */
    QString usernameById(int userId) override;

    /**
     * @brief Находит существующий личный чат или создаёт новый.
     */
    std::optional<int> getOrCreateChat(int userA, int userB) override;

    /**
     * @brief Сохраняет сообщение, если отправитель состоит в чате.
     */
    bool saveMessage(int chatId, int senderId, const QString& text) override;

    /**
     * @brief Загружает сообщения чата, созданные после указанного идентификатора.
     */
    QJsonArray getMessages(int chatId, int afterId) override;

    /**
     * @brief Проверяет участие пользователя в чате.
     */
    bool userInChat(int userId, int chatId) override;

  private:
    QSqlDatabase m_db;

    /**
     * @brief Создаёт случайную соль для хеширования пароля.
     */
    QString makeSalt() const;

    /**
     * @brief Вычисляет SHA-256 хеш пароля с солью.
     */
    QString hashPassword(const QString& password, const QString& salt) const;
};

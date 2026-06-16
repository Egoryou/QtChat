#pragma once

#include "NetworkClient.h"

#include <QWidget>

#include <memory>

class QLineEdit;
class QPushButton;
class QLabel;
class ChatWindow;

/**
 * @brief Окно входа и регистрации пользователя.
 *
 * Позволяет указать имя пользователя, пароль и собеседника, подключается к
 * серверу и открывает окно чата после успешной авторизации.
 */
class LoginWindow : public QWidget {
    Q_OBJECT

  public:
    /**
     * @brief Создаёт окно входа и начинает подключение к серверу.
     * @param host Адрес сервера.
     * @param port TCP-порт сервера.
     * @param parent Родительский виджет.
     */
    explicit LoginWindow(const QString& host, quint16 port, QWidget* parent = nullptr);
    ~LoginWindow() override;

  private slots:
    /**
     * @brief Проверяет поля формы и отправляет запрос входа.
     */
    void onLoginClicked();

    /**
     * @brief Проверяет поля формы и отправляет запрос регистрации.
     */
    void onRegisterClicked();

    /**
     * @brief Обрабатывает ответ сервера на запрос входа.
     */
    void onLoginResult(bool ok, const QString& error);

    /**
     * @brief Обрабатывает ответ сервера на запрос регистрации.
     */
    void onRegisterResult(bool ok, const QString& error);

    /**
     * @brief Показывает сетевую ошибку в строке состояния окна.
     */
    void onNetworkError(const QString& error);

  private:
    NetworkClient m_client;
    std::unique_ptr<ChatWindow> m_chatWindow;
    QString m_host;
    quint16 m_port;

    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QLineEdit* m_companionEdit;
    QLabel* m_statusLabel;

    QPushButton* m_loginButton;
    QPushButton* m_registerButton;
};

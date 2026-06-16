#include "LoginWindow.h"
#include "ChatRules.h"
#include "ChatWindow.h"
#include "NetworkClient.h"

#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <memory>

LoginWindow::LoginWindow(const QString& host, quint16 port, QWidget* parent): QWidget(parent), m_client(this), m_host(host), m_port(port) {
    setWindowTitle("Qt Chat — вход");
    resize(350, 250);

    m_usernameEdit = new QLineEdit(this);
    m_passwordEdit = new QLineEdit(this);
    m_companionEdit = new QLineEdit(this);
    m_statusLabel = new QLabel("Подключение к серверу...", this);

    m_loginButton = new QPushButton("Войти", this);
    m_registerButton = new QPushButton("Зарегистрироваться", this);

    m_usernameEdit->setPlaceholderText("Ваш логин");
    m_passwordEdit->setPlaceholderText("Ваш пароль");
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    m_companionEdit->setPlaceholderText("Логин пользователя для чата");

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Логин:", this));
    layout->addWidget(m_usernameEdit);
    layout->addWidget(new QLabel("Пароль:", this));
    layout->addWidget(m_passwordEdit);
    layout->addWidget(new QLabel("С кем открыть чат:", this));
    layout->addWidget(m_companionEdit);
    layout->addWidget(m_loginButton);
    layout->addWidget(m_registerButton);
    layout->addWidget(m_statusLabel);

    setLayout(layout);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginWindow::onLoginClicked);
    connect(m_registerButton, &QPushButton::clicked, this, &LoginWindow::onRegisterClicked);
    connect(&m_client, &NetworkClient::loginResult, this, &LoginWindow::onLoginResult);
    connect(&m_client, &NetworkClient::registerResult, this, &LoginWindow::onRegisterResult);
    connect(&m_client, &NetworkClient::errorOccurred, this, &LoginWindow::onNetworkError);
    connect(&m_client, &NetworkClient::connected, this,[this]() { m_statusLabel->setText("Подключено к серверу"); });

    m_client.connectToServer(m_host, m_port);
}

LoginWindow::~LoginWindow() = default;

void LoginWindow::onLoginClicked() {
    try {
        const QString username = ChatRules::requireValidUsername(m_usernameEdit->text());
        const QString companion = ChatRules::requireValidUsername(m_companionEdit->text());
        const QString password = m_passwordEdit->text();
        ChatRules::requireValidPassword(password);

        m_companionEdit->setText(companion);
        m_client.login(username, password);
    } catch (const std::exception& error) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(error.what()));
        return;
    }
}

void LoginWindow::onRegisterClicked() {
    try {
        const QString username = ChatRules::requireValidUsername(m_usernameEdit->text());
        const QString password = m_passwordEdit->text();
        ChatRules::requireValidPassword(password);

        m_client.registerUser(username, password);
    } catch (const std::exception& error) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(error.what()));
        return;
    }
}

void LoginWindow::onLoginResult(bool ok, const QString& error) {
    if (!ok) {
        QMessageBox::warning(this, "Ошибка входа", error);
        return;
    }

    QString companion = m_companionEdit->text().trimmed();

    m_chatWindow = std::make_unique<ChatWindow>(&m_client, companion);
    m_chatWindow->show();

    hide();
}

void LoginWindow::onRegisterResult(bool ok, const QString& error) {
    if (ok) {
        QMessageBox::information(this, "Регистрация", "Пользователь зарегистрирован");
    } else {
        QMessageBox::warning(this, "Ошибка регистрации", error);
    }
}

void LoginWindow::onNetworkError(const QString& error) {
    m_statusLabel->setText("Ошибка: " + error);
}

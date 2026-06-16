#include "ChatWindow.h"
#include "ChatRules.h"
#include "NetworkClient.h"

#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QTimer>

ChatWindow::ChatWindow(NetworkClient* client, const QString& companion, QWidget* parent): QWidget(parent), m_client(client), m_companion(companion) {
    setWindowTitle("Чат с " + companion);
    resize(600, 500);

    m_chatView = new QTextEdit(this);
    m_chatView->setReadOnly(true);
    m_messageEdit = new QLineEdit(this);
    m_messageEdit->setPlaceholderText("Введите сообщение...");
    m_sendButton = new QPushButton("Отправить", this);
    auto* mainLayout = new QVBoxLayout(this);
    auto* bottomLayout = new QHBoxLayout();
    bottomLayout->addWidget(m_messageEdit);
    bottomLayout->addWidget(m_sendButton);
    mainLayout->addWidget(m_chatView);
    mainLayout->addLayout(bottomLayout);
    setLayout(mainLayout);

    m_pollTimer.setInterval(2000);

    connect(m_sendButton, &QPushButton::clicked, this, &ChatWindow::onSendClicked);
    connect(m_messageEdit, &QLineEdit::returnPressed, this, &ChatWindow::onSendClicked);
    connect(&m_pollTimer, &QTimer::timeout, m_client, &NetworkClient::requestMessages);
    connect(m_client, &NetworkClient::chatOpened, this, &ChatWindow::onChatOpened);
    connect(m_client, &NetworkClient::messagesReceived, this, &ChatWindow::onMessagesReceived);
    connect(m_client, &NetworkClient::errorOccurred, this, &ChatWindow::onNetworkError);

    m_client->openChat(m_companion);
}

void ChatWindow::onSendClicked() {
    try {
        const QString text = ChatRules::requireValidMessageText(m_messageEdit->text());
        m_client->sendMessage(text);
        m_messageEdit->clear();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(error.what()));
        return;
    }
}

void ChatWindow::onChatOpened(bool ok, const QString& error) {
    if (!ok) {
        QMessageBox::warning(this, "Ошибка", error);
        close();
        return;
    }

    m_chatView->append("Чат открыт.");
    m_client->requestMessages();
    m_pollTimer.start();
}

void ChatWindow::onMessagesReceived(const QJsonArray& messages) {
    for (const QJsonValue& value : messages) {
        QJsonObject obj = value.toObject();

        QString sender = obj["sender"].toString();
        QString text = obj["text"].toString();
        QString createdAt = obj["created_at"].toString();
        m_chatView->append("[" + createdAt + "] " + sender + ": " + text);
    }
}

void ChatWindow::onNetworkError(const QString& error) {
    m_chatView->append("Ошибка сети: " + error);
}

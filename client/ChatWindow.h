#pragma once

#include <QTimer>
#include <QWidget>

class QTextEdit;
class QLineEdit;
class QPushButton;
class NetworkClient;

/**
 * @brief Главное окно личного чата.
 *
 * Отображает историю сообщений, отправляет новые сообщения через NetworkClient
 * и периодически запрашивает обновления с сервера.
 */
class ChatWindow : public QWidget {
    Q_OBJECT

  public:
    /**
     * @brief Создаёт окно чата и запрашивает открытие диалога с собеседником.
     * @param client Уже авторизованный сетевой клиент.
     * @param companion Имя пользователя-собеседника.
     * @param parent Родительский виджет.
     */
    explicit ChatWindow(NetworkClient* client, const QString& companion, QWidget* parent = nullptr);

  private slots:
    /**
     * @brief Проверяет текст из поля ввода и отправляет сообщение.
     */
    void onSendClicked();

    /**
     * @brief Запускает обновление истории после успешного открытия чата.
     */
    void onChatOpened(bool ok, const QString& error);

    /**
     * @brief Добавляет полученные сообщения в текстовую область чата.
     */
    void onMessagesReceived(const QJsonArray& messages);

    /**
     * @brief Показывает сетевую ошибку в истории чата.
     */
    void onNetworkError(const QString& error);

  private:
    NetworkClient* m_client;
    QString m_companion;

    QTextEdit* m_chatView;
    QLineEdit* m_messageEdit;
    QPushButton* m_sendButton;
    QTimer m_pollTimer;
};

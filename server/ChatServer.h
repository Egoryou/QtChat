#pragma once

#include "ClientConnection.h"

#include <QTcpServer>

#include <memory>
#include <vector>

class IDatabase;

/**
 * @brief TCP-сервер чата.
 *
 * Слушает входящие подключения и создаёт ClientConnection для каждого клиента.
 */
class ChatServer : public QTcpServer {
    Q_OBJECT

  public:
    /**
     * @brief Создаёт TCP-сервер с доступом к хранилищу чата.
     * @param db Интерфейс базы данных для новых подключений.
     * @param parent Родительский QObject.
     */
    explicit ChatServer(IDatabase* db, QObject* parent = nullptr);

  protected:
    /**
     * @brief Создаёт ClientConnection для принятого TCP-сокета.
     */
    void incomingConnection(qintptr socketDescriptor) override;

  private:
    IDatabase* m_db;
    std::vector<std::unique_ptr<ClientConnection>> m_connections;
};

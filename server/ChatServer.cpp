#include "ChatServer.h"
#include "IDatabase.h"
#include <algorithm>
#include <memory>

ChatServer::ChatServer(IDatabase* db, QObject* parent) : QTcpServer(parent), m_db(db) {}

void ChatServer::incomingConnection(qintptr socketDescriptor) {
    auto connection = std::make_unique<ClientConnection>(m_db);
    ClientConnection* connectionPtr = connection.get();

    connect(connectionPtr, &ClientConnection::disconnected, this,[this](ClientConnection* disconnectedConnection) {
                auto newEnd = std::remove_if(
                    m_connections.begin(), m_connections.end(),
                    [disconnectedConnection](const std::unique_ptr<ClientConnection>& connection) {
                        return connection.get() == disconnectedConnection;
                    });
                m_connections.erase(newEnd, m_connections.end());
            },
            Qt::QueuedConnection);

    m_connections.push_back(std::move(connection));
    connectionPtr->setSocketDescriptor(socketDescriptor);
}

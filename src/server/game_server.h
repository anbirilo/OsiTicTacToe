#pragma once

#include "ttt/game_session.h"

#include <QHash>
#include <QHostAddress>
#include <QObject>
#include <QString>

class QTcpServer;
class QTcpSocket;

namespace ttt {

/// Authoritative game server: one QTcpServer, any number of rooms, two players
/// per room. The same class powers the standalone `tttserver` executable and
/// the "create game" button in the GUI (local hosting).
class GameServer : public QObject
{
    Q_OBJECT

public:
    explicit GameServer(QObject* parent = nullptr);
    ~GameServer() override;

    /// Starts listening. Port 0 picks a free port; use port() to read it.
    bool start(quint16 port = 0, const QHostAddress& bindAddress = QHostAddress::AnyIPv4);
    void stop();

    bool isRunning() const;
    quint16 port() const;
    QString lastError() const { return m_lastError; }
    int clientCount() const { return m_clients.size(); }
    int roomCount() const { return m_rooms.size(); }

signals:
    void logMessage(const QString& text);
    void clientCountChanged(int count);

private:
    struct Client;
    struct Room;

    void onNewConnection();
    void onClientReadyRead(Client* client);
    void onClientDisconnected(Client* client);

    void handleMessage(Client* client, const QJsonObject& message);
    void handleHello(Client* client, const QJsonObject& message);
    void handleCreate(Client* client);
    void handleQuick(Client* client);
    void handleJoin(Client* client, const QString& code);
    void handleMove(Client* client, const QJsonObject& message);
    void handleChat(Client* client, const QJsonObject& message);
    void handleRematch(Client* client);
    void handleLeave(Client* client);

    Room* createRoom(Client* client);
    bool joinRoom(Client* client, Room* room);
    void leaveRoom(Client* client, bool notifyOpponent);
    void broadcastState(Room* room);
    void broadcastChat(Room* room, const QJsonObject& chat);
    QJsonObject stateFor(Room* room, Client* viewer) const;
    QJsonObject chatMessage(const QString& senderId, const QString& from, Mark mark,
                            const QString& text, bool system) const;

    void send(Client* client, const QJsonObject& message);
    void sendError(Client* client, const QString& code, const QString& message);
    void systemChat(Room* room, const QString& text);
    QString generateRoomCode() const;

    QTcpServer* m_server = nullptr;
    QHash<QTcpSocket*, Client*> m_clients;
    QHash<QString, Room*> m_rooms;
    QString m_lastError;
};

} // namespace ttt

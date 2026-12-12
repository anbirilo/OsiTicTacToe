#pragma once

#include "ttt/protocol.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

namespace ttt {

/// Thin client-side wrapper around QTcpSocket: performs the JSON handshake and
/// turns protocol messages into Qt signals.
class NetworkClient : public QObject
{
    Q_OBJECT

public:
    explicit NetworkClient(QObject* parent = nullptr);

    void connectToServer(const QString& host, quint16 port, const QString& playerName);
    void disconnectFromServer();

    bool isConnected() const { return m_ready; }
    QString playerName() const { return m_playerName; }
    QString serverHost() const { return m_host; }
    quint16 serverPort() const { return m_port; }

    void createRoom();
    void quickPlay();
    void joinRoom(const QString& code);
    void sendMove(int index);
    void sendChat(const QString& text);
    void requestRematch();
    void leaveRoom();

signals:
    void connectionReady(const QString& id, const QString& name, const QString& serverVersion);
    void connectionFailed(const QString& reason);
    void disconnected(const QString& reason);
    void stateReceived(const QJsonObject& state);
    void chatReceived(const QJsonObject& chat);
    void errorReceived(const QString& code, const QString& message);
    void opponentLeft(const QString& message);
    void leftRoom();

private:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QAbstractSocket::SocketError error);

    void sendObject(const QJsonObject& object);
    void reportFailure(const QString& reason);
    void resetState();

    QTcpSocket m_socket;
    proto::FrameParser m_parser;
    QTimer m_connectTimer;
    QString m_host;
    quint16 m_port = 0;
    QString m_playerName;
    bool m_ready = false;
    bool m_userClose = false;
    bool m_reported = false;
};

} // namespace ttt

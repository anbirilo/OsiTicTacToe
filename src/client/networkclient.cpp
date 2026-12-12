#include "networkclient.h"

#include <QJsonValue>

namespace ttt {

NetworkClient::NetworkClient(QObject* parent)
    : QObject(parent)
{
    connect(&m_socket, &QTcpSocket::connected, this, &NetworkClient::onConnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(&m_socket, &QTcpSocket::disconnected, this, &NetworkClient::onDisconnected);
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &NetworkClient::onSocketError);

    m_connectTimer.setSingleShot(true);
    m_connectTimer.setInterval(8000);
    connect(&m_connectTimer, &QTimer::timeout, this, [this] {
        if (m_ready)
            return;
        reportFailure(QStringLiteral("Сервер не отвечает (тайм-аут подключения)"));
        m_socket.abort();
    });
}

void NetworkClient::connectToServer(const QString& host, quint16 port, const QString& playerName)
{
    m_connectTimer.stop();

    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        m_userClose = true;
        m_socket.abort();
    }
    resetState();

    m_host = host;
    m_port = port;
    m_playerName = playerName;

    m_socket.connectToHost(host, port);
    m_connectTimer.start();
}

void NetworkClient::disconnectFromServer()
{
    m_connectTimer.stop();

    const bool wasActive = m_socket.state() != QAbstractSocket::UnconnectedState;
    m_userClose = true;
    if (wasActive)
        m_socket.abort();
    m_userClose = false;

    resetState();
}

void NetworkClient::resetState()
{
    m_parser.reset();
    m_ready = false;
    m_reported = false;
    m_userClose = false;
    m_connectTimer.stop();
}

void NetworkClient::onConnected()
{
    QJsonObject hello = proto::makeMessage(QStringLiteral("hello"));
    hello.insert(QStringLiteral("name"), m_playerName);
    hello.insert(QStringLiteral("client"), QStringLiteral("OsiTicTacToe-qt"));
    sendObject(hello);
}

void NetworkClient::onReadyRead()
{
    m_parser.feed(m_socket.readAll());

    if (m_parser.hasError()) {
        reportFailure(QStringLiteral("Ошибка протокола: %1").arg(m_parser.errorString()));
        m_socket.abort();
        return;
    }

    const QList<QJsonObject> messages = m_parser.takeMessages();
    for (const QJsonObject& message : messages) {
        const QString type = message.value(QStringLiteral("type")).toString();

        if (type == QLatin1String("welcome")) {
            m_ready = true;
            m_connectTimer.stop();
            emit connectionReady(message.value(QStringLiteral("id")).toString(),
                                 message.value(QStringLiteral("name")).toString(),
                                 message.value(QStringLiteral("serverVersion")).toString());
        } else if (type == QLatin1String("state")) {
            emit stateReceived(message);
        } else if (type == QLatin1String("chat")) {
            emit chatReceived(message);
        } else if (type == QLatin1String("error")) {
            const QString code = message.value(QStringLiteral("code")).toString();
            const QString text = message.value(QStringLiteral("message")).toString();
            if (!m_ready) {
                reportFailure(text.isEmpty() ? QStringLiteral("Сервер отклонил подключение")
                                             : text);
                m_socket.abort();
                return;
            }
            emit errorReceived(code, text);
        } else if (type == QLatin1String("opponentLeft")) {
            emit opponentLeft(message.value(QStringLiteral("message")).toString());
            return;
        } else if (type == QLatin1String("left")) {
            emit leftRoom();
            return;
        }
        // "pong" and unknown message types are ignored by the GUI.
    }
}

void NetworkClient::onDisconnected()
{
    m_connectTimer.stop();

    const bool suppressed = m_userClose || m_reported;
    m_ready = false;
    m_parser.reset();
    m_userClose = false;
    m_reported = false;

    if (!suppressed)
        emit disconnected(QStringLiteral("Соединение с сервером потеряно"));
}

void NetworkClient::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error);

    if (m_userClose || m_reported)
        return;

    const QString reason = m_socket.errorString();
    if (!m_ready) {
        reportFailure(QStringLiteral("Не удалось подключиться: %1").arg(reason));
    } else {
        m_reported = true;
        emit disconnected(QStringLiteral("Соединение потеряно: %1").arg(reason));
    }
}

void NetworkClient::reportFailure(const QString& reason)
{
    if (m_reported)
        return;
    m_reported = true;
    emit connectionFailed(reason);
}

void NetworkClient::sendObject(const QJsonObject& object)
{
    if (m_socket.state() != QAbstractSocket::ConnectedState)
        return;

    const QByteArray frame = proto::encodeFrame(object);
    if (frame.isEmpty())
        return;

    m_socket.write(frame);
    m_socket.flush();
}

void NetworkClient::createRoom()
{
    sendObject(proto::makeMessage(QStringLiteral("create")));
}

void NetworkClient::quickPlay()
{
    sendObject(proto::makeMessage(QStringLiteral("quick")));
}

void NetworkClient::joinRoom(const QString& code)
{
    QJsonObject message = proto::makeMessage(QStringLiteral("join"));
    message.insert(QStringLiteral("code"), code.trimmed().toUpper());
    sendObject(message);
}

void NetworkClient::sendMove(int index)
{
    QJsonObject message = proto::makeMessage(QStringLiteral("move"));
    message.insert(QStringLiteral("index"), index);
    sendObject(message);
}

void NetworkClient::sendChat(const QString& text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return;

    QJsonObject message = proto::makeMessage(QStringLiteral("chat"));
    message.insert(QStringLiteral("text"), trimmed);
    sendObject(message);
}

void NetworkClient::requestRematch()
{
    sendObject(proto::makeMessage(QStringLiteral("rematch")));
}

void NetworkClient::leaveRoom()
{
    sendObject(proto::makeMessage(QStringLiteral("leave")));
}

} // namespace ttt

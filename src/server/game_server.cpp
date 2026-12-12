#include "game_server.h"

#include "ttt/protocol.h"
#include "ttt/version.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonValue>
#include <QNetworkInterface>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUuid>

namespace ttt {

struct GameServer::Client
{
    QTcpSocket* socket = nullptr;
    proto::FrameParser parser;
    QString id;
    QString name;
    QString roomCode;
    Mark mark = Mark::None;
    bool welcomed = false;
    bool rematchReady = false;
};

struct GameServer::Room
{
    QString code;
    GameSession session;
    Client* x = nullptr;
    Client* o = nullptr;
    bool xReady = false;
    bool oReady = false;
};

namespace {

QString normalizeName(const QString& raw)
{
    QString name = raw.simplified();
    if (name.size() > kMaxNameLength)
        name.truncate(kMaxNameLength);
    return name;
}

QString normalizeCode(const QString& raw)
{
    return raw.trimmed().toUpper();
}

} // namespace

GameServer::GameServer(QObject* parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &GameServer::onNewConnection);
}

GameServer::~GameServer()
{
    stop();
}

bool GameServer::start(quint16 port, const QHostAddress& bindAddress)
{
    if (m_server->isListening())
        stop();

    if (!m_server->listen(bindAddress, port)) {
        m_lastError = m_server->errorString();
        emit logMessage(QStringLiteral("Не удалось запустить сервер: %1").arg(m_lastError));
        return false;
    }

    m_lastError.clear();
    emit logMessage(QStringLiteral("Сервер слушает %1:%2")
                        .arg(bindAddress.toString())
                        .arg(m_server->serverPort()));
    return true;
}

void GameServer::stop()
{
    m_server->close();

    const QList<Client*> clients = m_clients.values();
    m_clients.clear();

    for (Client* client : clients) {
        if (client->socket) {
            client->socket->disconnect(this);
            client->socket->abort();
            client->socket->deleteLater();
        }
        delete client;
    }

    qDeleteAll(m_rooms);
    m_rooms.clear();

    if (!clients.isEmpty())
        emit clientCountChanged(0);
}

bool GameServer::isRunning() const
{
    return m_server->isListening();
}

quint16 GameServer::port() const
{
    return m_server->serverPort();
}

void GameServer::onNewConnection()
{
    while (QTcpSocket* socket = m_server->nextPendingConnection()) {
        auto* client = new Client;
        client->socket = socket;
        client->id = QUuid::createUuid().toString(QUuid::WithoutBraces);

        socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);

        connect(socket, &QTcpSocket::readyRead, this, [this, client] {
            onClientReadyRead(client);
        });
        connect(socket, &QTcpSocket::disconnected, this, [this, client] {
            onClientDisconnected(client);
        });

        m_clients.insert(socket, client);
        emit clientCountChanged(m_clients.size());
        emit logMessage(QStringLiteral("Подключился клиент %1:%2")
                            .arg(socket->peerAddress().toString())
                            .arg(socket->peerPort()));
    }
}

void GameServer::onClientReadyRead(Client* client)
{
    if (!m_clients.contains(client->socket))
        return;

    client->parser.feed(client->socket->readAll());

    if (client->parser.hasError()) {
        sendError(client, QStringLiteral("protocol_error"), client->parser.errorString());
        client->socket->disconnectFromHost();
        return;
    }

    const QList<QJsonObject> messages = client->parser.takeMessages();
    for (const QJsonObject& message : messages) {
        if (!m_clients.contains(client->socket))
            return;
        handleMessage(client, message);
    }
}

void GameServer::onClientDisconnected(Client* client)
{
    if (!m_clients.contains(client->socket))
        return;

    const QString name = client->name;
    if (!client->roomCode.isEmpty())
        leaveRoom(client, true);

    m_clients.remove(client->socket);
    client->socket->deleteLater();
    delete client;

    emit clientCountChanged(m_clients.size());
    if (!name.isEmpty())
        emit logMessage(QStringLiteral("Клиент %1 отключился").arg(name));
}

void GameServer::handleMessage(Client* client, const QJsonObject& message)
{
    const QString type = message.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("hello")) {
        handleHello(client, message);
        return;
    }

    if (!client->welcomed) {
        sendError(client, QStringLiteral("hello_required"),
                  QStringLiteral("Сначала отправьте сообщение hello"));
        return;
    }

    if (type == QLatin1String("create")) {
        handleCreate(client);
    } else if (type == QLatin1String("quick")) {
        handleQuick(client);
    } else if (type == QLatin1String("join")) {
        handleJoin(client, normalizeCode(message.value(QStringLiteral("code")).toString()));
    } else if (type == QLatin1String("move")) {
        handleMove(client, message);
    } else if (type == QLatin1String("chat")) {
        handleChat(client, message);
    } else if (type == QLatin1String("rematch")) {
        handleRematch(client);
    } else if (type == QLatin1String("leave")) {
        handleLeave(client);
    } else if (type == QLatin1String("ping")) {
        QJsonObject pong = proto::makeMessage(QStringLiteral("pong"));
        pong.insert(QStringLiteral("t"), message.value(QStringLiteral("t")));
        pong.insert(QStringLiteral("time"), QDateTime::currentMSecsSinceEpoch());
        send(client, pong);
    } else {
        sendError(client, QStringLiteral("unknown_type"),
                  QStringLiteral("Неизвестный тип сообщения: %1").arg(type));
    }
}

void GameServer::handleHello(Client* client, const QJsonObject& message)
{
    if (client->welcomed) {
        sendError(client, QStringLiteral("already_welcomed"),
                  QStringLiteral("Вы уже представились"));
        return;
    }

    const QString name = normalizeName(message.value(QStringLiteral("name")).toString());
    if (name.isEmpty()) {
        sendError(client, QStringLiteral("name_required"),
                  QStringLiteral("Имя не может быть пустым"));
        return;
    }

    client->name = name;
    client->welcomed = true;

    QJsonObject welcome = proto::makeMessage(QStringLiteral("welcome"));
    welcome.insert(QStringLiteral("id"), client->id);
    welcome.insert(QStringLiteral("name"), client->name);
    welcome.insert(QStringLiteral("serverVersion"), QString::fromLatin1(kServerVersion));
    welcome.insert(QStringLiteral("appVersion"), QString::fromLatin1(kAppVersion));
    send(client, welcome);

    emit logMessage(QStringLiteral("Игрок %1 вошёл в игру").arg(client->name));
}

void GameServer::handleCreate(Client* client)
{
    if (!client->roomCode.isEmpty()) {
        sendError(client, QStringLiteral("already_in_room"),
                  QStringLiteral("Вы уже находитесь в комнате"));
        return;
    }
    createRoom(client);
}

void GameServer::handleQuick(Client* client)
{
    if (!client->roomCode.isEmpty()) {
        sendError(client, QStringLiteral("already_in_room"),
                  QStringLiteral("Вы уже находитесь в комнате"));
        return;
    }

    for (Room* room : m_rooms) {
        if (room->x && !room->o) {
            joinRoom(client, room);
            return;
        }
    }
    createRoom(client);
}

void GameServer::handleJoin(Client* client, const QString& code)
{
    if (!client->roomCode.isEmpty()) {
        sendError(client, QStringLiteral("already_in_room"),
                  QStringLiteral("Вы уже находитесь в комнате"));
        return;
    }
    if (code.isEmpty()) {
        sendError(client, QStringLiteral("code_required"),
                  QStringLiteral("Введите код комнаты"));
        return;
    }

    Room* room = m_rooms.value(code, nullptr);
    if (!room) {
        sendError(client, QStringLiteral("room_not_found"),
                  QStringLiteral("Комната %1 не найдена").arg(code));
        return;
    }

    joinRoom(client, room);
}

void GameServer::handleMove(Client* client, const QJsonObject& message)
{
    Room* room = m_rooms.value(client->roomCode, nullptr);
    if (!room) {
        sendError(client, QStringLiteral("not_in_room"),
                  QStringLiteral("Вы не находитесь в комнате"));
        return;
    }
    if (client->mark == Mark::None) {
        sendError(client, QStringLiteral("not_a_player"),
                  QStringLiteral("Вы не являетесь игроком этой комнаты"));
        return;
    }

    const QJsonValue indexValue = message.value(QStringLiteral("index"));
    if (!indexValue.isDouble()) {
        sendError(client, QStringLiteral("invalid_move"),
                  QStringLiteral("Поле index должно быть числом"));
        return;
    }

    const int index = indexValue.toInt(-1);
    if (!room->session.makeMove(client->mark, index)) {
        sendError(client, QStringLiteral("invalid_move"), room->session.lastError());
        return;
    }

    if (room->session.phase() == Phase::RoundFinished) {
        room->xReady = false;
        room->oReady = false;

        const Mark winner = room->session.winner();
        if (winner == Mark::None) {
            systemChat(room, QStringLiteral("Ничья! Раунд %1 завершён.")
                                 .arg(room->session.round()));
        } else {
            systemChat(room, QStringLiteral("Победил %1 (%2)! Раунд %3 завершён.")
                                 .arg(room->session.playerName(winner),
                                      markToString(winner))
                                 .arg(room->session.round()));
        }
    }

    broadcastState(room);
    emit logMessage(QStringLiteral("%1 сделал ход %2").arg(client->name).arg(index));
}

void GameServer::handleChat(Client* client, const QJsonObject& message)
{
    Room* room = m_rooms.value(client->roomCode, nullptr);
    if (!room) {
        sendError(client, QStringLiteral("not_in_room"),
                  QStringLiteral("Чат доступен только внутри комнаты"));
        return;
    }

    QString text = message.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty())
        return;
    if (text.size() > kMaxChatLength)
        text.truncate(kMaxChatLength);

    broadcastChat(room, chatMessage(client->id, client->name, client->mark, text, false));
}

void GameServer::handleRematch(Client* client)
{
    Room* room = m_rooms.value(client->roomCode, nullptr);
    if (!room) {
        sendError(client, QStringLiteral("not_in_room"),
                  QStringLiteral("Вы не находитесь в комнате"));
        return;
    }
    if (room->session.phase() != Phase::RoundFinished) {
        sendError(client, QStringLiteral("invalid_state"),
                  QStringLiteral("Раунд ещё не завершён"));
        return;
    }

    bool& ready = (client->mark == Mark::X) ? room->xReady : room->oReady;
    if (!ready) {
        ready = true;
        systemChat(room, QStringLiteral("%1 готов сыграть ещё раз.").arg(client->name));
    }

    if (room->xReady && room->oReady) {
        room->xReady = false;
        room->oReady = false;
        room->session.nextRound();
        broadcastState(room);
        systemChat(room, QStringLiteral("Раунд %1 начался!").arg(room->session.round()));
    } else {
        broadcastState(room);
    }
}

void GameServer::handleLeave(Client* client)
{
    if (!client->roomCode.isEmpty())
        leaveRoom(client, true);
    send(client, proto::makeMessage(QStringLiteral("left")));
}

GameServer::Room* GameServer::createRoom(Client* client)
{
    Room* room = new Room;
    room->code = generateRoomCode();
    room->x = client;
    room->session.setPlayers(client->name, QString());

    client->roomCode = room->code;
    client->mark = Mark::X;
    client->rematchReady = false;

    m_rooms.insert(room->code, room);

    send(client, stateFor(room, client));
    systemChat(room, QStringLiteral("Комната %1 создана. Ожидаем соперника.")
                          .arg(room->code));
    emit logMessage(QStringLiteral("%1 создал комнату %2")
                        .arg(client->name, room->code));
    return room;
}

bool GameServer::joinRoom(Client* client, Room* room)
{
    if (!room || !room->x || room->o) {
        sendError(client, QStringLiteral("room_full"),
                  QStringLiteral("Комната заполнена или недоступна"));
        return false;
    }

    room->o = client;
    room->xReady = false;
    room->oReady = false;

    client->roomCode = room->code;
    client->mark = Mark::O;

    room->session.setPlayers(room->x->name, client->name);
    room->session.startMatch();

    broadcastState(room);
    systemChat(room, QStringLiteral("%1 подключился. Игра началась!")
                          .arg(client->name));
    emit logMessage(QStringLiteral("%1 присоединился к комнате %2")
                        .arg(client->name, room->code));
    return true;
}

void GameServer::leaveRoom(Client* client, bool notifyOpponent)
{
    Room* room = m_rooms.value(client->roomCode, nullptr);
    if (!room) {
        client->roomCode.clear();
        client->mark = Mark::None;
        return;
    }

    Client* other = (room->x == client) ? room->o : room->x;
    const QString code = room->code;

    m_rooms.remove(code);
    client->roomCode.clear();
    client->mark = Mark::None;
    client->rematchReady = false;

    if (other) {
        other->roomCode.clear();
        other->mark = Mark::None;
        other->rematchReady = false;

        if (notifyOpponent) {
            QJsonObject notice = proto::makeMessage(QStringLiteral("opponentLeft"));
            notice.insert(QStringLiteral("message"),
                          QStringLiteral("%1 покинул комнату").arg(client->name));
            send(other, notice);
        }
    }

    delete room;

    emit logMessage(QStringLiteral("Комната %1 закрыта").arg(code));
}

void GameServer::broadcastState(Room* room)
{
    if (!room)
        return;
    if (room->x)
        send(room->x, stateFor(room, room->x));
    if (room->o)
        send(room->o, stateFor(room, room->o));
}

void GameServer::broadcastChat(Room* room, const QJsonObject& chat)
{
    if (!room)
        return;
    if (room->x)
        send(room->x, chat);
    if (room->o)
        send(room->o, chat);
}

QJsonObject GameServer::stateFor(Room* room, Client* viewer) const
{
    QJsonObject state = room->session.toJson();
    state.insert(QStringLiteral("type"), QStringLiteral("state"));
    state.insert(QStringLiteral("code"), room->code);
    state.insert(QStringLiteral("you"),
                 viewer ? markToString(viewer->mark) : QString());

    const bool viewerIsX = viewer && viewer->mark == Mark::X;
    state.insert(QStringLiteral("youReady"),
                 viewer ? (viewerIsX ? room->xReady : room->oReady) : false);
    state.insert(QStringLiteral("opponentReady"),
                 viewer ? (viewerIsX ? room->oReady : room->xReady) : false);

    QJsonArray players;
    for (const Mark mark : {Mark::X, Mark::O}) {
        const bool isX = (mark == Mark::X);
        Client* occupant = isX ? room->x : room->o;

        QJsonObject player;
        player.insert(QStringLiteral("mark"), markToString(mark));
        player.insert(QStringLiteral("name"), room->session.playerName(mark));
        player.insert(QStringLiteral("score"), room->session.score(mark));
        player.insert(QStringLiteral("ready"), isX ? room->xReady : room->oReady);
        player.insert(QStringLiteral("connected"), occupant != nullptr);
        players.append(player);
    }
    state.insert(QStringLiteral("players"), players);

    return state;
}

QJsonObject GameServer::chatMessage(const QString& senderId, const QString& from,
                                    Mark mark, const QString& text, bool system) const
{
    QJsonObject chat = proto::makeMessage(QStringLiteral("chat"));
    chat.insert(QStringLiteral("sender"), senderId);
    chat.insert(QStringLiteral("from"), from);
    chat.insert(QStringLiteral("mark"), markToString(mark));
    chat.insert(QStringLiteral("text"), text);
    chat.insert(QStringLiteral("system"), system);
    chat.insert(QStringLiteral("ts"), QDateTime::currentMSecsSinceEpoch());
    return chat;
}

void GameServer::send(Client* client, const QJsonObject& message)
{
    if (!client || !client->socket)
        return;
    if (client->socket->state() != QAbstractSocket::ConnectedState)
        return;

    const QByteArray frame = proto::encodeFrame(message);
    if (!frame.isEmpty())
        client->socket->write(frame);
}

void GameServer::sendError(Client* client, const QString& code, const QString& message)
{
    send(client, proto::makeError(code, message));
}

void GameServer::systemChat(Room* room, const QString& text)
{
    broadcastChat(room, chatMessage(QStringLiteral("server"), QString(), Mark::None,
                                    text, true));
}

QString GameServer::generateRoomCode() const
{
    static const QString alphabet = QStringLiteral("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
    auto* rng = QRandomGenerator::global();

    for (int attempt = 0; attempt < 1000; ++attempt) {
        QString code;
        code.reserve(kRoomCodeLength);
        for (int i = 0; i < kRoomCodeLength; ++i)
            code.append(alphabet.at(rng->bounded(alphabet.size())));

        if (!m_rooms.contains(code))
            return code;
    }

    // Practically unreachable: 32^4 = 1 048 576 combinations.
    return QStringLiteral("FULL");
}

} // namespace ttt

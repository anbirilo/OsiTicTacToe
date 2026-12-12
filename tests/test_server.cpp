#include "game_server.h"
#include "ttt/protocol.h"

#include <QElapsedTimer>
#include <QHostAddress>
#include <QJsonArray>
#include <QTcpSocket>
#include <QtTest>

#include <functional>

using namespace ttt;

namespace {

int cellAt(const QJsonObject& state, int index)
{
    const QJsonArray board = state.value(QStringLiteral("board")).toArray();
    if (index < 0 || index >= board.size())
        return -1;
    return board.at(index).toInt(-1);
}

QJsonObject moveMessage(int index)
{
    QJsonObject message = proto::makeMessage(QStringLiteral("move"));
    message.insert(QStringLiteral("index"), index);
    return message;
}

QJsonObject joinMessage(const QString& code)
{
    QJsonObject message = proto::makeMessage(QStringLiteral("join"));
    message.insert(QStringLiteral("code"), code);
    return message;
}

QJsonObject chatMessage(const QString& text)
{
    QJsonObject message = proto::makeMessage(QStringLiteral("chat"));
    message.insert(QStringLiteral("text"), text);
    return message;
}

/// Small asynchronous TCP client used to drive the real server in tests.
class TestPeer : public QObject
{
public:
    explicit TestPeer(QObject* parent = nullptr)
        : QObject(parent)
    {
        connect(&m_socket, &QTcpSocket::readyRead, this, [this] {
            m_parser.feed(m_socket.readAll());
            m_messages.append(m_parser.takeMessages());
        });
    }

    bool connectTo(quint16 port)
    {
        m_socket.connectToHost(QHostAddress::LocalHost, port);
        return waitFor([this] {
            return m_socket.state() == QAbstractSocket::ConnectedState;
        });
    }

    void send(const QJsonObject& message)
    {
        m_socket.write(proto::encodeFrame(message));
        m_socket.flush();
    }

    void hello(const QString& name)
    {
        QJsonObject message = proto::makeMessage(QStringLiteral("hello"));
        message.insert(QStringLiteral("name"), name);
        send(message);
    }

    void sendSimple(const QString& type)
    {
        send(proto::makeMessage(type));
    }

    bool waitFor(const std::function<bool()>& predicate, int timeoutMs = 5000)
    {
        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < timeoutMs) {
            if (predicate())
                return true;
            QTest::qWait(10);
        }
        return predicate();
    }

    QList<QJsonObject> messagesOfType(const QString& type) const
    {
        QList<QJsonObject> result;
        for (const QJsonObject& message : m_messages) {
            if (message.value(QStringLiteral("type")).toString() == type)
                result.append(message);
        }
        return result;
    }

    QJsonObject last(const QString& type) const
    {
        const QList<QJsonObject> list = messagesOfType(type);
        return list.isEmpty() ? QJsonObject() : list.last();
    }

    QJsonObject lastState() const { return last(QStringLiteral("state")); }

    bool waitForMessage(const QString& type, int timeoutMs = 5000)
    {
        return waitFor([this, type] { return !messagesOfType(type).isEmpty(); }, timeoutMs);
    }

    bool waitForState(const QString& phase, int timeoutMs = 5000)
    {
        return waitFor([this, phase] {
            const QJsonObject state = lastState();
            return !state.isEmpty()
                && state.value(QStringLiteral("phase")).toString() == phase;
        }, timeoutMs);
    }

    bool waitForError(const QString& code, int timeoutMs = 5000)
    {
        return waitFor([this, code] {
            const QList<QJsonObject> errors = messagesOfType(QStringLiteral("error"));
            for (const QJsonObject& error : errors) {
                if (error.value(QStringLiteral("code")).toString() == code)
                    return true;
            }
            return false;
        }, timeoutMs);
    }

    QTcpSocket& socket() { return m_socket; }
    const QList<QJsonObject>& messages() const { return m_messages; }

private:
    QTcpSocket m_socket;
    proto::FrameParser m_parser;
    QList<QJsonObject> m_messages;
};

struct PairFixture
{
    GameServer server;
    TestPeer alice;
    TestPeer bob;
    QString code;
};

bool setUpPair(PairFixture& fixture,
               const QString& aliceName = QStringLiteral("Алиса"),
               const QString& bobName = QStringLiteral("Боб"))
{
    if (!fixture.server.start(0))
        return false;

    if (!fixture.alice.connectTo(fixture.server.port()))
        return false;
    fixture.alice.hello(aliceName);
    if (!fixture.alice.waitForMessage(QStringLiteral("welcome")))
        return false;

    fixture.alice.sendSimple(QStringLiteral("create"));
    if (!fixture.alice.waitForState(QStringLiteral("waiting")))
        return false;
    fixture.code = fixture.alice.lastState().value(QStringLiteral("code")).toString();
    if (fixture.code.size() != 4)
        return false;

    if (!fixture.bob.connectTo(fixture.server.port()))
        return false;
    fixture.bob.hello(bobName);
    if (!fixture.bob.waitForMessage(QStringLiteral("welcome")))
        return false;

    fixture.bob.send(joinMessage(fixture.code));
    return fixture.alice.waitForState(QStringLiteral("playing"))
        && fixture.bob.waitForState(QStringLiteral("playing"));
}

} // namespace

class TestServer : public QObject
{
    Q_OBJECT

private slots:
    void handshakeAndJoin();
    void illegalMessages();
    void fullGameAndRematch();
    void quickMatchPairsPlayers();
    void disconnectNotifiesOpponent();
    void rejectsEmptyName();
    void serverStartStop();
};

void TestServer::handshakeAndJoin()
{
    PairFixture fixture;
    QVERIFY2(setUpPair(fixture), "could not set up a room with two players");

    const QJsonObject aliceWelcome = fixture.alice.last(QStringLiteral("welcome"));
    QCOMPARE(aliceWelcome.value(QStringLiteral("name")).toString(), QStringLiteral("Алиса"));
    QVERIFY(!aliceWelcome.value(QStringLiteral("id")).toString().isEmpty());
    QVERIFY(!aliceWelcome.value(QStringLiteral("serverVersion")).toString().isEmpty());

    const QJsonObject aliceState = fixture.alice.lastState();
    const QJsonObject bobState = fixture.bob.lastState();

    QCOMPARE(aliceState.value(QStringLiteral("you")).toString(), QStringLiteral("X"));
    QCOMPARE(bobState.value(QStringLiteral("you")).toString(), QStringLiteral("O"));
    QCOMPARE(aliceState.value(QStringLiteral("phase")).toString(), QStringLiteral("playing"));
    QCOMPARE(aliceState.value(QStringLiteral("round")).toInt(), 1);
    QCOMPARE(aliceState.value(QStringLiteral("turn")).toString(), QStringLiteral("X"));
    QCOMPARE(aliceState.value(QStringLiteral("code")).toString(), fixture.code);

    const QJsonArray players = aliceState.value(QStringLiteral("players")).toArray();
    QCOMPARE(players.size(), 2);
    QCOMPARE(players.at(0).toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("Алиса"));
    QCOMPARE(players.at(1).toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("Боб"));
    QVERIFY(players.at(1).toObject().value(QStringLiteral("connected")).toBool());

    QCOMPARE(fixture.server.clientCount(), 2);
    QCOMPARE(fixture.server.roomCount(), 1);
}

void TestServer::illegalMessages()
{
    GameServer server;
    QVERIFY(server.start(0));

    TestPeer peer;
    QVERIFY(peer.connectTo(server.port()));

    // Anything except hello is rejected before the handshake.
    peer.sendSimple(QStringLiteral("create"));
    QVERIFY(peer.waitForError(QStringLiteral("hello_required")));

    peer.hello(QStringLiteral("Тест"));
    QVERIFY(peer.waitForMessage(QStringLiteral("welcome")));

    peer.send(joinMessage(QString()));
    QVERIFY(peer.waitForError(QStringLiteral("code_required")));

    peer.send(joinMessage(QStringLiteral("ZZZZ")));
    QVERIFY(peer.waitForError(QStringLiteral("room_not_found")));

    peer.sendSimple(QStringLiteral("create"));
    QVERIFY(peer.waitForState(QStringLiteral("waiting")));

    // Only one player in the room -> no moves allowed.
    peer.send(moveMessage(0));
    QVERIFY(peer.waitForError(QStringLiteral("invalid_move")));

    peer.send(moveMessage(100));
    QVERIFY(peer.waitForError(QStringLiteral("invalid_move")));

    peer.send(chatMessage(QStringLiteral("   "))); // ignored, must not crash
    QJsonObject ping = proto::makeMessage(QStringLiteral("ping"));
    ping.insert(QStringLiteral("t"), 123);
    peer.send(ping);
    QVERIFY(peer.waitForMessage(QStringLiteral("pong")));
    QCOMPARE(peer.last(QStringLiteral("pong")).value(QStringLiteral("t")).toInt(), 123);

    peer.sendSimple(QStringLiteral("hello")); // already welcomed
    QVERIFY(peer.waitForError(QStringLiteral("already_welcomed")));

    QJsonObject unknown = proto::makeMessage(QStringLiteral("bogus"));
    peer.send(unknown);
    QVERIFY(peer.waitForError(QStringLiteral("unknown_type")));
}

void TestServer::fullGameAndRematch()
{
    PairFixture fixture;
    QVERIFY2(setUpPair(fixture), "could not set up a room with two players");

    // O cannot move first.
    fixture.bob.send(moveMessage(0));
    QVERIFY(fixture.bob.waitForError(QStringLiteral("invalid_move")));

    // X: 0, 4, 8  /  O: 3, 5  -> X wins on the main diagonal.
    fixture.alice.send(moveMessage(0));
    QVERIFY(fixture.bob.waitFor([&] { return cellAt(fixture.bob.lastState(), 0) == 1; }));

    fixture.bob.send(moveMessage(3));
    QVERIFY(fixture.alice.waitFor([&] { return cellAt(fixture.alice.lastState(), 3) == 2; }));

    fixture.alice.send(moveMessage(4));
    QVERIFY(fixture.bob.waitFor([&] { return cellAt(fixture.bob.lastState(), 4) == 1; }));

    fixture.bob.send(moveMessage(5));
    QVERIFY(fixture.alice.waitFor([&] { return cellAt(fixture.alice.lastState(), 5) == 2; }));

    fixture.alice.send(moveMessage(8));
    QVERIFY(fixture.alice.waitForState(QStringLiteral("round_finished")));
    QVERIFY(fixture.bob.waitForState(QStringLiteral("round_finished")));

    const QJsonObject finished = fixture.alice.lastState();
    QCOMPARE(finished.value(QStringLiteral("winner")).toString(), QStringLiteral("X"));
    QCOMPARE(finished.value(QStringLiteral("scores")).toObject()
                 .value(QStringLiteral("X")).toInt(), 1);
    QCOMPARE(finished.value(QStringLiteral("scores")).toObject()
                 .value(QStringLiteral("O")).toInt(), 0);

    const QJsonArray line = finished.value(QStringLiteral("winningLine")).toArray();
    QCOMPARE(line.size(), 3);
    QCOMPARE(line.at(0).toInt(), 0);
    QCOMPARE(line.at(1).toInt(), 4);
    QCOMPARE(line.at(2).toInt(), 8);

    // Chat inside the room is delivered to the opponent. System messages about
    // the finished round may be in the queue as well, so wait for our text.
    fixture.alice.send(chatMessage(QStringLiteral("Хорошая игра!")));
    QVERIFY(fixture.bob.waitFor([&] {
        const QList<QJsonObject> chats = fixture.bob.messagesOfType(QStringLiteral("chat"));
        for (const QJsonObject& item : chats) {
            if (!item.value(QStringLiteral("system")).toBool()
                && item.value(QStringLiteral("text")).toString()
                       == QStringLiteral("Хорошая игра!")) {
                return true;
            }
        }
        return false;
    }));
    const QJsonObject chat = fixture.bob.last(QStringLiteral("chat"));
    QCOMPARE(chat.value(QStringLiteral("text")).toString(), QStringLiteral("Хорошая игра!"));
    QCOMPARE(chat.value(QStringLiteral("from")).toString(), QStringLiteral("Алиса"));
    QCOMPARE(chat.value(QStringLiteral("system")).toBool(), false);

    // Rematch requires both players to be ready.
    fixture.alice.sendSimple(QStringLiteral("rematch"));
    QVERIFY(fixture.alice.waitFor([&] {
        return fixture.alice.lastState().value(QStringLiteral("youReady")).toBool();
    }));
    QVERIFY(!fixture.bob.lastState().value(QStringLiteral("youReady")).toBool());

    fixture.bob.sendSimple(QStringLiteral("rematch"));
    QVERIFY(fixture.alice.waitForState(QStringLiteral("playing")));
    QVERIFY(fixture.bob.waitForState(QStringLiteral("playing")));

    const QJsonObject second = fixture.alice.lastState();
    QCOMPARE(second.value(QStringLiteral("round")).toInt(), 2);
    QCOMPARE(second.value(QStringLiteral("turn")).toString(), QStringLiteral("O"));
    QCOMPARE(cellAt(second, 0), 0);
    QCOMPARE(second.value(QStringLiteral("scores")).toObject()
                 .value(QStringLiteral("X")).toInt(), 1);

    // O starts the second round.
    fixture.bob.send(moveMessage(0));
    QVERIFY(fixture.alice.waitFor([&] { return cellAt(fixture.alice.lastState(), 0) == 2; }));
}

void TestServer::quickMatchPairsPlayers()
{
    GameServer server;
    QVERIFY(server.start(0));

    TestPeer alice;
    TestPeer bob;
    TestPeer charlie;

    QVERIFY(alice.connectTo(server.port()));
    alice.hello(QStringLiteral("Alice"));
    QVERIFY(alice.waitForMessage(QStringLiteral("welcome")));
    alice.sendSimple(QStringLiteral("quick"));
    QVERIFY(alice.waitForState(QStringLiteral("waiting")));
    const QString firstCode = alice.lastState().value(QStringLiteral("code")).toString();

    QVERIFY(bob.connectTo(server.port()));
    bob.hello(QStringLiteral("Bob"));
    QVERIFY(bob.waitForMessage(QStringLiteral("welcome")));
    bob.sendSimple(QStringLiteral("quick"));
    QVERIFY(bob.waitForState(QStringLiteral("playing")));
    QCOMPARE(bob.lastState().value(QStringLiteral("code")).toString(), firstCode);
    QVERIFY(alice.waitForState(QStringLiteral("playing")));

    // The third player must get a fresh room instead of a full one.
    QVERIFY(charlie.connectTo(server.port()));
    charlie.hello(QStringLiteral("Charlie"));
    QVERIFY(charlie.waitForMessage(QStringLiteral("welcome")));
    charlie.sendSimple(QStringLiteral("quick"));
    QVERIFY(charlie.waitForState(QStringLiteral("waiting")));
    QVERIFY(charlie.lastState().value(QStringLiteral("code")).toString() != firstCode);
    QCOMPARE(server.roomCount(), 2);

    // A full room cannot be joined by code.
    TestPeer dave;
    QVERIFY(dave.connectTo(server.port()));
    dave.hello(QStringLiteral("Dave"));
    QVERIFY(dave.waitForMessage(QStringLiteral("welcome")));
    dave.send(joinMessage(firstCode));
    QVERIFY(dave.waitForError(QStringLiteral("room_full")));
}

void TestServer::disconnectNotifiesOpponent()
{
    PairFixture fixture;
    QVERIFY2(setUpPair(fixture), "could not set up a room with two players");

    fixture.bob.socket().disconnectFromHost();
    QVERIFY(fixture.alice.waitForMessage(QStringLiteral("opponentLeft")));
    QCOMPARE(fixture.alice.last(QStringLiteral("opponentLeft"))
                 .value(QStringLiteral("message")).toString(),
             QStringLiteral("Боб покинул комнату"));
    QVERIFY(fixture.alice.waitFor([&] { return fixture.server.clientCount() == 1; }));

    // The remaining player can start over.
    fixture.alice.sendSimple(QStringLiteral("quick"));
    QVERIFY(fixture.alice.waitForState(QStringLiteral("waiting")));
    QVERIFY(!fixture.alice.lastState().value(QStringLiteral("code")).toString().isEmpty());
}

void TestServer::rejectsEmptyName()
{
    GameServer server;
    QVERIFY(server.start(0));

    TestPeer peer;
    QVERIFY(peer.connectTo(server.port()));
    peer.hello(QStringLiteral("   "));
    QVERIFY(peer.waitForError(QStringLiteral("name_required")));

    // The connection stays usable.
    peer.hello(QStringLiteral("  Иван  "));
    QVERIFY(peer.waitForMessage(QStringLiteral("welcome")));
    QCOMPARE(peer.last(QStringLiteral("welcome")).value(QStringLiteral("name")).toString(),
             QStringLiteral("Иван"));
}

void TestServer::serverStartStop()
{
    GameServer server;
    QVERIFY(!server.isRunning());
    QVERIFY(server.start(0));
    QVERIFY(server.isRunning());
    QVERIFY(server.port() > 0);

    const quint16 port = server.port();
    server.stop();
    QVERIFY(!server.isRunning());

    // The server can be started again (e.g. after closing the hosted room).
    QVERIFY(server.start(0));
    QVERIFY(server.isRunning());
    QVERIFY(server.port() > 0);
    Q_UNUSED(port);
}

QTEST_GUILESS_MAIN(TestServer)
#include "test_server.moc"

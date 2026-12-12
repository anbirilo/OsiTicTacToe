#include "ttt/game_session.h"

#include <QtTest>

using namespace ttt;

class TestGameSession : public QObject
{
    Q_OBJECT

private slots:
    void playersAndStart();
    void turnValidation();
    void winUpdatesScore();
    void drawGivesNoScore();
    void rematchAndAlternatingFirstMove();
    void serialization();
};

void TestGameSession::playersAndStart()
{
    GameSession session;
    QCOMPARE(session.phase(), Phase::Waiting);
    QVERIFY(!session.hasBothPlayers());
    QVERIFY(!session.startMatch());

    session.setPlayers(QStringLiteral("Алиса"), QString());
    QVERIFY(!session.hasBothPlayers());
    QCOMPARE(session.playerName(Mark::X), QStringLiteral("Алиса"));
    QCOMPARE(session.phase(), Phase::Waiting);

    session.setPlayers(QStringLiteral("Алиса"), QStringLiteral("Боб"));
    QVERIFY(session.hasBothPlayers());
    QVERIFY(session.startMatch());
    QCOMPARE(session.phase(), Phase::Playing);
    QCOMPARE(session.round(), 1);
    QCOMPARE(session.turn(), Mark::X);
    QCOMPARE(session.score(Mark::X), 0);
    QCOMPARE(session.score(Mark::O), 0);
}

void TestGameSession::turnValidation()
{
    GameSession session;
    session.setPlayers(QStringLiteral("A"), QStringLiteral("B"));
    QVERIFY(session.startMatch());

    QVERIFY(!session.makeMove(Mark::O, 0));
    QVERIFY(!session.lastError().isEmpty());
    QCOMPARE(session.board().moveCount(), 0);

    QVERIFY(session.makeMove(Mark::X, 0));
    QCOMPARE(session.turn(), Mark::O);

    QVERIFY(!session.makeMove(Mark::X, 1));
    QVERIFY(!session.makeMove(Mark::O, 0));
    QVERIFY(!session.makeMove(Mark::O, -1));
    QVERIFY(!session.makeMove(Mark::O, 9));
    QVERIFY(session.makeMove(Mark::O, 1));
    QCOMPARE(session.turn(), Mark::X);
    QCOMPARE(session.lastMove(), 1);
}

void TestGameSession::winUpdatesScore()
{
    GameSession session;
    session.setPlayers(QStringLiteral("A"), QStringLiteral("B"));
    QVERIFY(session.startMatch());

    QVERIFY(session.makeMove(Mark::X, 0));
    QVERIFY(session.makeMove(Mark::O, 3));
    QVERIFY(session.makeMove(Mark::X, 4));
    QVERIFY(session.makeMove(Mark::O, 5));
    QVERIFY(session.makeMove(Mark::X, 8));

    QCOMPARE(session.phase(), Phase::RoundFinished);
    QCOMPARE(session.winner(), Mark::X);
    QCOMPARE(session.score(Mark::X), 1);
    QCOMPARE(session.score(Mark::O), 0);
    QCOMPARE(session.winningLine().size(), 3);
    QCOMPARE(session.winningLine().at(0), 0);
    QCOMPARE(session.winningLine().at(1), 4);
    QCOMPARE(session.winningLine().at(2), 8);

    // No moves after the round is over.
    QVERIFY(!session.makeMove(Mark::O, 1));
    QVERIFY(!session.makeMove(Mark::X, 2));
}

void TestGameSession::drawGivesNoScore()
{
    GameSession session;
    session.setPlayers(QStringLiteral("A"), QStringLiteral("B"));
    QVERIFY(session.startMatch());

    const int moves[9] = {0, 1, 2, 4, 3, 5, 7, 6, 8};
    for (int i = 0; i < 9; ++i) {
        const Mark mark = (i % 2 == 0) ? Mark::X : Mark::O;
        QVERIFY(session.makeMove(mark, moves[i]));
    }

    QCOMPARE(session.phase(), Phase::RoundFinished);
    QCOMPARE(session.winner(), Mark::None);
    QVERIFY(session.board().isDraw());
    QCOMPARE(session.score(Mark::X), 0);
    QCOMPARE(session.score(Mark::O), 0);
    QVERIFY(session.nextRound());
}

void TestGameSession::rematchAndAlternatingFirstMove()
{
    GameSession session;
    session.setPlayers(QStringLiteral("A"), QStringLiteral("B"));
    QVERIFY(session.startMatch());

    QVERIFY(session.makeMove(Mark::X, 0));
    QVERIFY(session.makeMove(Mark::O, 1));
    QVERIFY(session.makeMove(Mark::X, 4));
    QVERIFY(session.makeMove(Mark::O, 3));
    QVERIFY(session.makeMove(Mark::X, 8));
    QCOMPARE(session.phase(), Phase::RoundFinished);

    QVERIFY(session.nextRound());
    QCOMPARE(session.round(), 2);
    QCOMPARE(session.turn(), Mark::O); // first move alternates
    QCOMPARE(session.board().moveCount(), 0);
    QCOMPARE(session.score(Mark::X), 1); // score is kept
    QCOMPARE(session.phase(), Phase::Playing);

    QVERIFY(!session.nextRound()); // cannot skip a running round

    QVERIFY(session.makeMove(Mark::O, 0));
    QVERIFY(session.makeMove(Mark::X, 1));
    QVERIFY(session.makeMove(Mark::O, 4));
    QVERIFY(session.makeMove(Mark::X, 3));
    QVERIFY(session.makeMove(Mark::O, 8));
    QCOMPARE(session.phase(), Phase::RoundFinished);
    QCOMPARE(session.score(Mark::O), 1);

    QVERIFY(session.nextRound());
    QCOMPARE(session.round(), 3);
    QCOMPARE(session.turn(), Mark::X);
}

void TestGameSession::serialization()
{
    GameSession session;
    session.setPlayers(QStringLiteral("Алиса"), QStringLiteral("Боб"));
    QVERIFY(session.startMatch());
    QVERIFY(session.makeMove(Mark::X, 4));
    QVERIFY(session.makeMove(Mark::O, 0));

    const QJsonObject object = session.toJson();
    QCOMPARE(object.value(QStringLiteral("turn")).toString(), QStringLiteral("X"));
    QCOMPARE(object.value(QStringLiteral("phase")).toString(), QStringLiteral("playing"));
    QCOMPARE(object.value(QStringLiteral("round")).toInt(), 1);
    QCOMPARE(object.value(QStringLiteral("scores")).toObject()
                 .value(QStringLiteral("X")).toInt(), 0);

    bool ok = false;
    const GameSession restored = GameSession::fromJson(object, &ok);
    QVERIFY(ok);
    QCOMPARE(restored.playerName(Mark::X), QStringLiteral("Алиса"));
    QCOMPARE(restored.playerName(Mark::O), QStringLiteral("Боб"));
    QCOMPARE(restored.turn(), session.turn());
    QCOMPARE(restored.phase(), session.phase());
    QCOMPARE(restored.round(), session.round());
    QCOMPARE(restored.lastMove(), session.lastMove());
    for (int i = 0; i < Board::CellCount; ++i)
        QCOMPARE(restored.board().at(i), session.board().at(i));
}

QTEST_GUILESS_MAIN(TestGameSession)
#include "test_gamesession.moc"

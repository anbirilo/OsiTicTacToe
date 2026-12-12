#include "ttt/board.h"

#include <QtTest>

using namespace ttt;

class TestBoard : public QObject
{
    Q_OBJECT

private slots:
    void initialBoard();
    void rejectsInvalidMoves();
    void win_data();
    void win();
    void noFalseWin();
    void draw();
    void resetAndAvailableMoves();
    void jsonRoundTrip();
    void jsonRejectsInvalid_data();
    void jsonRejectsInvalid();
};

void TestBoard::initialBoard()
{
    Board board;
    QCOMPARE(board.moveCount(), 0);
    QVERIFY(!board.isFull());
    QVERIFY(!board.isDraw());
    QCOMPARE(board.winner(), Mark::None);
    for (int i = 0; i < Board::CellCount; ++i) {
        QCOMPARE(board.at(i), Mark::None);
        QVERIFY(board.isEmpty(i));
    }
    QCOMPARE(board.availableMoves().size(), 9);
}

void TestBoard::rejectsInvalidMoves()
{
    Board board;
    QVERIFY(!board.place(-1, Mark::X));
    QVERIFY(!board.place(9, Mark::X));
    QVERIFY(!board.place(0, Mark::None));

    QVERIFY(board.place(0, Mark::X));
    QVERIFY(!board.place(0, Mark::O));
    QVERIFY(!board.place(0, Mark::X));
    QCOMPARE(board.at(0), Mark::X);
    QCOMPARE(board.moveCount(), 1);
    QCOMPARE(board.at(-1), Mark::None);
    QCOMPARE(board.at(42), Mark::None);
}

void TestBoard::win_data()
{
    QTest::addColumn<int>("a");
    QTest::addColumn<int>("b");
    QTest::addColumn<int>("c");
    QTest::addColumn<int>("filler1");
    QTest::addColumn<int>("filler2");
    QTest::addColumn<int>("mark");

    // rows
    QTest::newRow("row-0") << 0 << 1 << 2 << 3 << 4 << int(Mark::X);
    QTest::newRow("row-1") << 3 << 4 << 5 << 0 << 1 << int(Mark::X);
    QTest::newRow("row-2") << 6 << 7 << 8 << 0 << 1 << int(Mark::O);
    // columns
    QTest::newRow("col-0") << 0 << 3 << 6 << 1 << 2 << int(Mark::X);
    QTest::newRow("col-1") << 1 << 4 << 7 << 0 << 2 << int(Mark::O);
    QTest::newRow("col-2") << 2 << 5 << 8 << 0 << 1 << int(Mark::X);
    // diagonals
    QTest::newRow("diag-main") << 0 << 4 << 8 << 1 << 2 << int(Mark::X);
    QTest::newRow("diag-anti") << 2 << 4 << 6 << 0 << 1 << int(Mark::O);
}

void TestBoard::win()
{
    QFETCH(int, a);
    QFETCH(int, b);
    QFETCH(int, c);
    QFETCH(int, filler1);
    QFETCH(int, filler2);
    QFETCH(int, mark);

    const Mark winnerMark = static_cast<Mark>(mark);
    const Mark other = opponentMark(winnerMark);

    Board board;
    QVERIFY(board.place(a, winnerMark));
    QVERIFY(board.place(b, winnerMark));
    QVERIFY(board.place(filler1, other));
    QVERIFY(board.place(filler2, other));
    QCOMPARE(board.winner(), Mark::None);

    QVERIFY(board.place(c, winnerMark));
    QVector<int> line;
    QCOMPARE(board.winner(&line), winnerMark);
    QCOMPARE(line.size(), 3);
    QCOMPARE(line.at(0), a);
    QCOMPARE(line.at(1), b);
    QCOMPARE(line.at(2), c);
}

void TestBoard::noFalseWin()
{
    Board board;
    QVERIFY(board.place(0, Mark::X));
    QVERIFY(board.place(1, Mark::X));
    QVERIFY(board.place(2, Mark::O));
    QVERIFY(board.place(3, Mark::O));
    QVERIFY(board.place(4, Mark::O));
    QVERIFY(board.place(5, Mark::X));
    QVERIFY(board.place(6, Mark::X));
    QVERIFY(board.place(7, Mark::X));
    QVERIFY(board.place(8, Mark::O));
    QCOMPARE(board.winner(), Mark::None);
    QVERIFY(board.isFull());
    QVERIFY(board.isDraw());
}

void TestBoard::draw()
{
    Board board;
    // X: 0,2,3,7,8   O: 1,4,5,6 -> classic draw
    const int moves[9] = {0, 1, 2, 4, 3, 5, 7, 6, 8};
    for (int i = 0; i < 9; ++i) {
        const Mark mark = (i % 2 == 0) ? Mark::X : Mark::O;
        QVERIFY(board.place(moves[i], mark));
    }
    QVERIFY(board.isFull());
    QCOMPARE(board.moveCount(), 9);
    QCOMPARE(board.winner(), Mark::None);
    QVERIFY(board.isDraw());
}

void TestBoard::resetAndAvailableMoves()
{
    Board board;
    QVERIFY(board.place(4, Mark::X));
    QVERIFY(board.place(0, Mark::O));

    QVector<int> moves = board.availableMoves();
    QCOMPARE(moves.size(), 7);
    QVERIFY(!moves.contains(0));
    QVERIFY(!moves.contains(4));

    board.reset();
    QCOMPARE(board.moveCount(), 0);
    QCOMPARE(board.availableMoves().size(), 9);
}

void TestBoard::jsonRoundTrip()
{
    Board board;
    board.place(0, Mark::X);
    board.place(4, Mark::O);
    board.place(8, Mark::X);

    const QJsonArray array = board.toJson();
    QCOMPARE(array.size(), Board::CellCount);

    bool ok = false;
    const Board restored = Board::fromJson(array, &ok);
    QVERIFY(ok);
    for (int i = 0; i < Board::CellCount; ++i)
        QCOMPARE(restored.at(i), board.at(i));
}

void TestBoard::jsonRejectsInvalid_data()
{
    QTest::addColumn<QJsonArray>("array");

    QTest::newRow("empty") << QJsonArray();
    QTest::newRow("too-short") << QJsonArray{0, 0, 0};
    QTest::newRow("too-long") << QJsonArray{0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    QTest::newRow("wrong-type") << QJsonArray{0, 0, 0, 0, QStringLiteral("x"), 0, 0, 0, 0};
    QTest::newRow("out-of-range") << QJsonArray{0, 0, 0, 0, 3, 0, 0, 0, 0};
    QTest::newRow("negative") << QJsonArray{0, 0, 0, 0, -1, 0, 0, 0, 0};
}

void TestBoard::jsonRejectsInvalid()
{
    QFETCH(QJsonArray, array);
    bool ok = true;
    const Board board = Board::fromJson(array, &ok);
    QVERIFY(!ok);
    QCOMPARE(board.moveCount(), 0);
}

QTEST_GUILESS_MAIN(TestBoard)
#include "test_board.moc"

#pragma once

#include <array>

#include <QJsonArray>
#include <QString>
#include <QVector>

namespace ttt {

/// Cell state: empty, cross or nought.
enum class Mark : int {
    None = 0,
    X = 1,
    O = 2
};

Mark opponentMark(Mark mark);
QString markToString(Mark mark);
Mark markFromString(const QString& text);
QString markToSymbol(Mark mark); // "X" / "O", same as markToString but for UI

/// Immutable-size 3x3 tic-tac-toe board with move validation and win detection.
/// This class is intentionally free of any Qt GUI/network code: it lives in the
/// shared library and is covered by unit tests.
class Board
{
public:
    static constexpr int Size = 3;
    static constexpr int CellCount = Size * Size;

    Board();

    void reset();

    Mark at(int index) const;
    bool isEmpty(int index) const;
    bool isValidIndex(int index) const;
    bool isFull() const;
    int moveCount() const;

    /// Places \p mark into \p index. Returns false for an invalid or occupied cell.
    bool place(int index, Mark mark);

    /// Returns the winning mark or Mark::None. Fills \p line with the three
    /// winning cell indexes when the pointer is not null.
    Mark winner(QVector<int>* line = nullptr) const;
    bool isDraw() const;

    QVector<int> availableMoves() const;

    QJsonArray toJson() const;
    static Board fromJson(const QJsonArray& array, bool* ok = nullptr);

private:
    std::array<Mark, CellCount> m_cells{};
};

} // namespace ttt

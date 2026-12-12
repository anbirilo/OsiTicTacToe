#include "ttt/board.h"

#include <QJsonValue>

namespace ttt {
namespace {

constexpr int kWinLines[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, // rows
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, // columns
    {0, 4, 8}, {2, 4, 6}             // diagonals
};

} // namespace

Mark opponentMark(Mark mark)
{
    switch (mark) {
    case Mark::X:
        return Mark::O;
    case Mark::O:
        return Mark::X;
    case Mark::None:
        break;
    }
    return Mark::None;
}

QString markToString(Mark mark)
{
    switch (mark) {
    case Mark::X:
        return QStringLiteral("X");
    case Mark::O:
        return QStringLiteral("O");
    case Mark::None:
        break;
    }
    return QString();
}

Mark markFromString(const QString& text)
{
    const QString value = text.trimmed().toUpper();
    if (value == QLatin1String("X"))
        return Mark::X;
    if (value == QLatin1String("O"))
        return Mark::O;
    return Mark::None;
}

QString markToSymbol(Mark mark)
{
    return markToString(mark);
}

Board::Board()
{
    reset();
}

void Board::reset()
{
    m_cells.fill(Mark::None);
}

Mark Board::at(int index) const
{
    return isValidIndex(index) ? m_cells[static_cast<std::size_t>(index)] : Mark::None;
}

bool Board::isEmpty(int index) const
{
    return isValidIndex(index) && m_cells[static_cast<std::size_t>(index)] == Mark::None;
}

bool Board::isValidIndex(int index) const
{
    return index >= 0 && index < CellCount;
}

bool Board::isFull() const
{
    for (const Mark cell : m_cells) {
        if (cell == Mark::None)
            return false;
    }
    return true;
}

int Board::moveCount() const
{
    int count = 0;
    for (const Mark cell : m_cells) {
        if (cell != Mark::None)
            ++count;
    }
    return count;
}

bool Board::place(int index, Mark mark)
{
    if (!isValidIndex(index) || mark == Mark::None)
        return false;
    if (m_cells[static_cast<std::size_t>(index)] != Mark::None)
        return false;

    m_cells[static_cast<std::size_t>(index)] = mark;
    return true;
}

Mark Board::winner(QVector<int>* line) const
{
    for (const auto& cells : kWinLines) {
        const Mark first = at(cells[0]);
        if (first != Mark::None && first == at(cells[1]) && first == at(cells[2])) {
            if (line) {
                line->clear();
                line->append(cells[0]);
                line->append(cells[1]);
                line->append(cells[2]);
            }
            return first;
        }
    }
    return Mark::None;
}

bool Board::isDraw() const
{
    return isFull() && winner() == Mark::None;
}

QVector<int> Board::availableMoves() const
{
    QVector<int> moves;
    for (int i = 0; i < CellCount; ++i) {
        if (m_cells[static_cast<std::size_t>(i)] == Mark::None)
            moves.append(i);
    }
    return moves;
}

QJsonArray Board::toJson() const
{
    QJsonArray array;
    for (const Mark cell : m_cells)
        array.append(static_cast<int>(cell));
    return array;
}

Board Board::fromJson(const QJsonArray& array, bool* ok)
{
    Board board;
    if (array.size() != CellCount) {
        if (ok)
            *ok = false;
        return board;
    }

    for (int i = 0; i < CellCount; ++i) {
        const QJsonValue value = array.at(i);
        if (!value.isDouble()) {
            if (ok)
                *ok = false;
            board.reset();
            return board;
        }
        const int raw = value.toInt(-1);
        if (raw < static_cast<int>(Mark::None) || raw > static_cast<int>(Mark::O)) {
            if (ok)
                *ok = false;
            board.reset();
            return board;
        }
        board.m_cells[static_cast<std::size_t>(i)] = static_cast<Mark>(raw);
    }

    if (ok)
        *ok = true;
    return board;
}

} // namespace ttt

#pragma once

#include "ttt/board.h"

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace ttt {

/// Lifecycle of a single room.
enum class Phase {
    Waiting,       ///< only one player is connected
    Playing,       ///< a round is in progress
    RoundFinished  ///< somebody won or the board is full
};

QString phaseToString(Phase phase);
Phase phaseFromString(const QString& text);

/// Complete game state of one room: players, board, turn, scores and round.
/// The server owns one GameSession per room; the class has no network or GUI
/// dependencies and can be tested in isolation.
class GameSession
{
public:
    GameSession();

    void reset();

    void setPlayers(const QString& xName, const QString& oName);
    void setPlayer(Mark mark, const QString& name);
    void clearPlayers();
    bool hasBothPlayers() const;

    QString playerName(Mark mark) const;
    int score(Mark mark) const;
    int round() const;

    /// Resets scores and starts round 1. Requires both players.
    bool startMatch();
    /// Starts the next round keeping the score. Requires RoundFinished.
    bool nextRound();
    /// Resets the board and starts a round with the current round number.
    bool startRound();

    bool makeMove(Mark who, int index);
    bool makeMove(int index); // move made by the player whose turn it is

    const Board& board() const { return m_board; }
    Phase phase() const { return m_phase; }
    Mark turn() const { return m_turn; }
    Mark winner() const { return m_winner; }
    QVector<int> winningLine() const { return m_winningLine; }
    int lastMove() const { return m_lastMove; }
    QString lastError() const { return m_lastError; }

    QJsonObject toJson() const;
    static GameSession fromJson(const QJsonObject& object, bool* ok = nullptr);

private:
    void finishRound(Mark winner);

    QString m_names[3]; // indexed by static_cast<int>(Mark)
    int m_scores[3] = {0, 0, 0};
    Board m_board;
    Mark m_turn = Mark::X;
    Phase m_phase = Phase::Waiting;
    Mark m_winner = Mark::None;
    QVector<int> m_winningLine;
    int m_round = 0;
    int m_lastMove = -1;
    QString m_lastError;
};

} // namespace ttt

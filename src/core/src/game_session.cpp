#include "ttt/game_session.h"

#include <QJsonArray>
#include <QJsonValue>

namespace ttt {

QString phaseToString(Phase phase)
{
    switch (phase) {
    case Phase::Waiting:
        return QStringLiteral("waiting");
    case Phase::Playing:
        return QStringLiteral("playing");
    case Phase::RoundFinished:
        return QStringLiteral("round_finished");
    }
    return QStringLiteral("waiting");
}

Phase phaseFromString(const QString& text)
{
    if (text == QLatin1String("playing"))
        return Phase::Playing;
    if (text == QLatin1String("round_finished"))
        return Phase::RoundFinished;
    return Phase::Waiting;
}

GameSession::GameSession()
{
    reset();
}

void GameSession::reset()
{
    for (auto& name : m_names)
        name.clear();
    for (int& score : m_scores)
        score = 0;
    m_board.reset();
    m_turn = Mark::X;
    m_phase = Phase::Waiting;
    m_winner = Mark::None;
    m_winningLine.clear();
    m_round = 0;
    m_lastMove = -1;
    m_lastError.clear();
}

void GameSession::setPlayers(const QString& xName, const QString& oName)
{
    setPlayer(Mark::X, xName);
    setPlayer(Mark::O, oName);
}

void GameSession::setPlayer(Mark mark, const QString& name)
{
    if (mark == Mark::None)
        return;
    m_names[static_cast<int>(mark)] = name.trimmed();
}

void GameSession::clearPlayers()
{
    setPlayer(Mark::X, QString());
    setPlayer(Mark::O, QString());
    m_phase = Phase::Waiting;
}

bool GameSession::hasBothPlayers() const
{
    return !playerName(Mark::X).isEmpty() && !playerName(Mark::O).isEmpty();
}

QString GameSession::playerName(Mark mark) const
{
    if (mark == Mark::None)
        return QString();
    return m_names[static_cast<int>(mark)];
}

int GameSession::score(Mark mark) const
{
    if (mark == Mark::None)
        return 0;
    return m_scores[static_cast<int>(mark)];
}

int GameSession::round() const
{
    return m_round;
}

bool GameSession::startMatch()
{
    if (!hasBothPlayers()) {
        m_lastError = QStringLiteral("Оба игрока должны быть подключены");
        return false;
    }

    for (int& score : m_scores)
        score = 0;
    m_round = 1;
    return startRound();
}

bool GameSession::nextRound()
{
    if (m_phase != Phase::RoundFinished) {
        m_lastError = QStringLiteral("Текущий раунд ещё не завершён");
        return false;
    }
    ++m_round;
    return startRound();
}

bool GameSession::startRound()
{
    if (!hasBothPlayers()) {
        m_lastError = QStringLiteral("Оба игрока должны быть подключены");
        return false;
    }

    m_board.reset();
    m_winner = Mark::None;
    m_winningLine.clear();
    m_lastMove = -1;
    m_phase = Phase::Playing;
    // First move alternates between rounds: X starts round 1, O starts round 2, ...
    m_turn = (m_round % 2 == 1) ? Mark::X : Mark::O;
    m_lastError.clear();
    return true;
}

bool GameSession::makeMove(Mark who, int index)
{
    m_lastError.clear();

    if (!hasBothPlayers()) {
        m_lastError = QStringLiteral("Соперник ещё не подключился");
        return false;
    }
    if (m_phase != Phase::Playing) {
        m_lastError = QStringLiteral("Раунд не активен");
        return false;
    }
    if (who != Mark::X && who != Mark::O) {
        m_lastError = QStringLiteral("Неизвестный игрок");
        return false;
    }
    if (who != m_turn) {
        m_lastError = QStringLiteral("Сейчас ход соперника");
        return false;
    }
    if (!m_board.place(index, who)) {
        m_lastError = QStringLiteral("Клетка занята или не существует");
        return false;
    }

    m_lastMove = index;

    QVector<int> line;
    const Mark win = m_board.winner(&line);
    if (win != Mark::None) {
        finishRound(win);
    } else if (m_board.isFull()) {
        finishRound(Mark::None);
    } else {
        m_turn = opponentMark(m_turn);
    }

    return true;
}

bool GameSession::makeMove(int index)
{
    return makeMove(m_turn, index);
}

void GameSession::finishRound(Mark winner)
{
    m_phase = Phase::RoundFinished;
    m_winner = winner;
    if (winner != Mark::None) {
        m_winningLine.clear();
        m_board.winner(&m_winningLine);
        ++m_scores[static_cast<int>(winner)];
    } else {
        m_winningLine.clear();
    }
    m_turn = Mark::None;
    m_lastError.clear();
}

QJsonObject GameSession::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("board"), m_board.toJson());
    object.insert(QStringLiteral("turn"), markToString(m_turn));
    object.insert(QStringLiteral("phase"), phaseToString(m_phase));
    if (m_winner == Mark::None)
        object.insert(QStringLiteral("winner"), QJsonValue::Null);
    else
        object.insert(QStringLiteral("winner"), markToString(m_winner));

    QJsonArray line;
    for (const int cell : m_winningLine)
        line.append(cell);
    object.insert(QStringLiteral("winningLine"), line);

    object.insert(QStringLiteral("round"), m_round);
    object.insert(QStringLiteral("moveCount"), m_board.moveCount());
    object.insert(QStringLiteral("lastMove"), m_lastMove);

    QJsonObject scores;
    scores.insert(QStringLiteral("X"), m_scores[static_cast<int>(Mark::X)]);
    scores.insert(QStringLiteral("O"), m_scores[static_cast<int>(Mark::O)]);
    object.insert(QStringLiteral("scores"), scores);

    QJsonObject players;
    players.insert(QStringLiteral("X"), playerName(Mark::X));
    players.insert(QStringLiteral("O"), playerName(Mark::O));
    object.insert(QStringLiteral("players"), players);

    return object;
}

GameSession GameSession::fromJson(const QJsonObject& object, bool* ok)
{
    GameSession session;
    bool success = true;

    const QJsonArray boardArray = object.value(QStringLiteral("board")).toArray();
    if (!boardArray.isEmpty()) {
        bool boardOk = false;
        session.m_board = Board::fromJson(boardArray, &boardOk);
        success = success && boardOk;
    }

    session.m_phase = phaseFromString(object.value(QStringLiteral("phase")).toString());
    session.m_turn = markFromString(object.value(QStringLiteral("turn")).toString());
    session.m_winner = markFromString(object.value(QStringLiteral("winner")).toString());
    session.m_round = object.value(QStringLiteral("round")).toInt(0);
    session.m_lastMove = object.value(QStringLiteral("lastMove")).toInt(-1);

    const QJsonObject scores = object.value(QStringLiteral("scores")).toObject();
    session.m_scores[static_cast<int>(Mark::X)] = scores.value(QStringLiteral("X")).toInt(0);
    session.m_scores[static_cast<int>(Mark::O)] = scores.value(QStringLiteral("O")).toInt(0);

    const QJsonObject players = object.value(QStringLiteral("players")).toObject();
    session.setPlayer(Mark::X, players.value(QStringLiteral("X")).toString());
    session.setPlayer(Mark::O, players.value(QStringLiteral("O")).toString());

    session.m_winningLine.clear();
    const QJsonArray line = object.value(QStringLiteral("winningLine")).toArray();
    for (const QJsonValue& value : line)
        session.m_winningLine.append(value.toInt(-1));

    if (session.m_winner == Mark::None && session.m_phase == Phase::Playing)
        success = success && session.m_turn != Mark::None;

    if (ok)
        *ok = success;
    return session;
}

} // namespace ttt

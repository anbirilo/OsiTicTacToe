#pragma once

#include <QVector>
#include <QWidget>

/// Draws the 3x3 board with QPainter: grid, marks, hover ghost, winning line.
/// Mouse input is translated into cellClicked(index).
class BoardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BoardWidget(QWidget* parent = nullptr);

    void setBoard(const QVector<int>& cells);
    void setMyMark(int mark);       // 1 = X, 2 = O
    void setInteractive(bool on);   // true only when it is our turn
    void setWinningLine(const QVector<int>& line);
    void setLastMove(int index);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void cellClicked(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QRectF boardRect() const;
    QRectF cellRect(int index) const;
    int cellAt(const QPointF& point) const;
    void drawMark(QPainter& painter, int mark, const QRectF& cell, qreal opacity = 1.0) const;

    QVector<int> m_cells;
    QVector<int> m_winningLine;
    int m_myMark = 1;
    int m_hover = -1;
    int m_lastMove = -1;
    bool m_interactive = false;
};

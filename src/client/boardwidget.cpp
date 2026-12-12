#include "boardwidget.h"

#include <QMouseEvent>
#include <QPainter>

#include <algorithm>

namespace {

constexpr int kSize = 3;
constexpr int kCells = kSize * kSize;

const QColor kBoardColor(0x10, 0x18, 0x28);
const QColor kBorderColor(0x22, 0x30, 0x4a);
const QColor kGridColor(0x24, 0x31, 0x49);
const QColor kHoverColor(0x1a, 0x24, 0x37);
const QColor kWinColor(0x22, 0xc5, 0x5e);
const QColor kXColor(0x38, 0xbd, 0xf8);
const QColor kOColor(0xfb, 0xbf, 0x24);

} // namespace

BoardWidget::BoardWidget(QWidget* parent)
    : QWidget(parent)
{
    m_cells.fill(0, kCells);
    setMouseTracking(true);
    setMinimumSize(260, 260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BoardWidget::setBoard(const QVector<int>& cells)
{
    m_cells = cells;
    if (m_cells.size() != kCells)
        m_cells.fill(0, kCells);
    update();
}

void BoardWidget::setMyMark(int mark)
{
    m_myMark = mark;
    update();
}

void BoardWidget::setInteractive(bool on)
{
    if (m_interactive == on)
        return;
    m_interactive = on;
    if (!on)
        m_hover = -1;
    setCursor(on ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void BoardWidget::setWinningLine(const QVector<int>& line)
{
    m_winningLine = line;
    update();
}

void BoardWidget::setLastMove(int index)
{
    m_lastMove = index;
    update();
}

QSize BoardWidget::sizeHint() const
{
    return QSize(440, 440);
}

QSize BoardWidget::minimumSizeHint() const
{
    return QSize(260, 260);
}

QRectF BoardWidget::boardRect() const
{
    const qreal side = std::min(width(), height()) - 12.0;
    return QRectF((width() - side) / 2.0, (height() - side) / 2.0, side, side);
}

QRectF BoardWidget::cellRect(int index) const
{
    const QRectF board = boardRect();
    const qreal cell = board.width() / kSize;
    const int row = index / kSize;
    const int column = index % kSize;
    return QRectF(board.left() + column * cell, board.top() + row * cell, cell, cell);
}

int BoardWidget::cellAt(const QPointF& point) const
{
    const QRectF board = boardRect();
    if (!board.contains(point))
        return -1;

    const qreal cell = board.width() / kSize;
    const int column = static_cast<int>((point.x() - board.left()) / cell);
    const int row = static_cast<int>((point.y() - board.top()) / cell);
    if (column < 0 || column >= kSize || row < 0 || row >= kSize)
        return -1;
    return row * kSize + column;
}

void BoardWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF board = boardRect();

    painter.setPen(Qt::NoPen);
    painter.setBrush(kBoardColor);
    painter.drawRoundedRect(board, 20, 20);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(kBorderColor, 2));
    painter.drawRoundedRect(board.adjusted(1, 1, -1, -1), 20, 20);

    // Highlight winning cells behind everything else.
    for (const int index : m_winningLine) {
        if (index < 0 || index >= kCells)
            continue;
        QColor fill = kWinColor;
        fill.setAlpha(38);
        painter.setBrush(fill);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(cellRect(index).adjusted(6, 6, -6, -6), 14, 14);
    }

    if (m_interactive && m_hover >= 0 && m_hover < kCells && m_cells.value(m_hover) == 0) {
        painter.setBrush(kHoverColor);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(cellRect(m_hover).adjusted(6, 6, -6, -6), 14, 14);
    }

    painter.setPen(QPen(kGridColor, 2));
    for (int i = 1; i < kSize; ++i) {
        const qreal offset = board.width() / kSize * i;
        painter.drawLine(QPointF(board.left() + offset, board.top() + 14),
                         QPointF(board.left() + offset, board.bottom() - 14));
        painter.drawLine(QPointF(board.left() + 14, board.top() + offset),
                         QPointF(board.right() - 14, board.top() + offset));
    }

    for (int index = 0; index < kCells; ++index) {
        const int value = m_cells.value(index);
        if (value == 0)
            continue;
        drawMark(painter, value, cellRect(index));
    }

    if (m_interactive && m_hover >= 0 && m_hover < kCells && m_cells.value(m_hover) == 0)
        drawMark(painter, m_myMark, cellRect(m_hover), 0.25);

    // Winning line through the centres of the winning cells.
    if (m_winningLine.size() == 3) {
        const QPointF first = cellRect(m_winningLine.at(0)).center();
        const QPointF last = cellRect(m_winningLine.at(2)).center();
        QColor lineColor = kWinColor;
        lineColor.setAlpha(120);
        QPen pen(lineColor, std::max(4.0, board.width() / kSize * 0.06));
        pen.setCapStyle(Qt::RoundCap);
        painter.setPen(pen);
        painter.drawLine(first, last);
    }

    if (m_lastMove >= 0 && m_lastMove < kCells && m_cells.value(m_lastMove) != 0) {
        const QRectF cell = cellRect(m_lastMove);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0x7f, 0x92, 0xb0, 150));
        painter.drawEllipse(QPointF(cell.right() - cell.width() * 0.18,
                                    cell.top() + cell.width() * 0.18),
                            3.5, 3.5);
    }
}

void BoardWidget::drawMark(QPainter& painter, int mark, const QRectF& cell, qreal opacity) const
{
    if (mark != 1 && mark != 2)
        return;

    painter.save();
    painter.setOpacity(opacity);

    const qreal margin = cell.width() * 0.27;
    const QRectF area = cell.adjusted(margin, margin, -margin, -margin);
    const qreal width = std::max(6.0, cell.width() * 0.1);

    QPen pen(mark == 1 ? kXColor : kOColor);
    pen.setWidthF(width);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);

    if (mark == 1) {
        painter.drawLine(area.topLeft(), area.bottomRight());
        painter.drawLine(area.topRight(), area.bottomLeft());
    } else {
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(area);
    }

    painter.restore();
}

void BoardWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_interactive) {
        QWidget::mousePressEvent(event);
        return;
    }

    const int index = cellAt(event->position());
    if (index >= 0 && index < kCells && m_cells.value(index) == 0)
        emit cellClicked(index);
}

void BoardWidget::mouseMoveEvent(QMouseEvent* event)
{
    const int index = m_interactive ? cellAt(event->position()) : -1;
    const int hover = (index >= 0 && m_cells.value(index) == 0) ? index : -1;
    if (hover != m_hover) {
        m_hover = hover;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void BoardWidget::leaveEvent(QEvent* event)
{
    if (m_hover != -1) {
        m_hover = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

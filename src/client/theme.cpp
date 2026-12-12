#include "theme.h"

namespace theme {

QString styleSheet()
{
    return QStringLiteral(R"(
QWidget {
    color: #e8eefc;
    font-size: 14px;
}

QMainWindow, QWidget#Root {
    background-color: #0b1220;
}

QFrame[card="true"] {
    background-color: #141c2b;
    border: 1px solid #22304a;
    border-radius: 18px;
}

QFrame[card="true"][accent="true"] {
    border: 1px solid #2f6fed;
}

QLabel[role="logo"] {
    background-color: #2f6fed;
    border-radius: 16px;
    color: #ffffff;
    font-size: 22px;
    font-weight: 900;
}

QLabel[role="appTitle"] {
    font-size: 32px;
    font-weight: 800;
    color: #f7faff;
}

QLabel[role="appSubtitle"] {
    font-size: 15px;
    color: #93a4c1;
}

QLabel[role="title"] {
    font-size: 20px;
    font-weight: 700;
    color: #f2f6ff;
}

QLabel[role="playerName"] {
    font-size: 16px;
    font-weight: 700;
    color: #f2f6ff;
}

QLabel[role="section"] {
    font-size: 11px;
    font-weight: 700;
    color: #7f92b0;
}

QLabel[role="muted"] {
    color: #93a4c1;
}

QLabel[role="hint"] {
    color: #6e819e;
    font-size: 12px;
}

QLabel[role="turn"] {
    font-size: 26px;
    font-weight: 800;
    color: #f7faff;
}

QLabel[role="status"] {
    font-size: 13px;
    color: #93a4c1;
}

QLabel[role="roomCode"] {
    font-family: "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 24px;
    font-weight: 800;
    color: #7dd3fc;
}

QLabel[role="score"] {
    font-size: 28px;
    font-weight: 800;
    color: #f7faff;
}

QLabel[role="badge"] {
    border-radius: 12px;
    font-size: 22px;
    font-weight: 800;
}

QPushButton {
    background-color: #1b2639;
    border: 1px solid #2b3b57;
    border-radius: 11px;
    padding: 10px 18px;
    font-size: 14px;
    font-weight: 600;
    color: #dfe8f8;
}

QPushButton:hover {
    background-color: #24334c;
    border-color: #3a5177;
}

QPushButton:pressed {
    background-color: #172134;
}

QPushButton:disabled {
    color: #5d6f88;
    background-color: #121a28;
    border-color: #1d2940;
}

QPushButton#Primary {
    background-color: #2f6fed;
    border: none;
    color: #ffffff;
}

QPushButton#Primary:hover {
    background-color: #3f7df3;
}

QPushButton#Primary:pressed {
    background-color: #255bc9;
}

QPushButton#Primary:disabled {
    background-color: #1d3f80;
    color: #93a9cc;
}

QPushButton#Ghost {
    background-color: transparent;
}

QPushButton#Danger {
    background-color: transparent;
    border-color: #3a2a36;
    color: #c9a4b4;
}

QPushButton#Danger:hover {
    border-color: #ef4444;
    color: #fca5a5;
    background-color: #241720;
}

QLineEdit, QSpinBox {
    background-color: #0d1524;
    border: 1px solid #26344e;
    border-radius: 10px;
    padding: 10px 12px;
    color: #eef4ff;
    selection-background-color: #2f6fed;
}

QLineEdit:focus, QSpinBox:focus {
    border: 1px solid #3b82f6;
}

QLineEdit:disabled, QSpinBox:disabled {
    color: #5d6f88;
    background-color: #0a111d;
    border-color: #1b2639;
}

QTextBrowser {
    background-color: #0d1524;
    border: 1px solid #26344e;
    border-radius: 12px;
    padding: 6px;
    color: #dbe6f7;
    selection-background-color: #2f6fed;
}

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 2px;
}

QScrollBar::handle:vertical {
    background: #2b3b57;
    border-radius: 4px;
    min-height: 24px;
}

QScrollBar::handle:vertical:hover {
    background: #3b5074;
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
}

QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}

QToolTip {
    background-color: #141c2b;
    color: #e8eefc;
    border: 1px solid #2b3b57;
    padding: 6px;
}
)");
}

} // namespace theme

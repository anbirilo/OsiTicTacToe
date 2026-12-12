#include "mainwindow.h"

#include "boardwidget.h"
#include "game_server.h"
#include "networkclient.h"
#include "ttt/config.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDebug>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkInterface>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>

using ttt::GameServer;
using ttt::NetworkClient;

namespace {

QLabel* sectionLabel(const QString& text)
{
    auto* label = new QLabel(text);
    label->setProperty("role", "section");
    return label;
}

QFrame* separator()
{
    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFixedHeight(1);
    line->setStyleSheet(QStringLiteral("background-color:#22304a; border:none;"));
    return line;
}

void styleBadge(QLabel* label, const QString& mark)
{
    QString style;
    if (mark == QLatin1String("X")) {
        style = QStringLiteral(
            "background-color:#1F38BDF8; color:#38bdf8; border:1px solid #6638BDF8;");
    } else if (mark == QLatin1String("O")) {
        style = QStringLiteral(
            "background-color:#1FFBBF24; color:#fbbf24; border:1px solid #66FBBF24;");
    } else {
        style = QStringLiteral(
            "background-color:#142134; color:#64748b; border:1px solid #2b3b57;");
    }

    label->setStyleSheet(style
                         + QStringLiteral(
                             "border-radius:12px; font-size:22px; font-weight:800;"));
    label->setText(mark.isEmpty() ? QStringLiteral("?") : mark);
}

QString statusColor(const QString& hex)
{
    return QStringLiteral("color:%1;").arg(hex);
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Крестики-нолики онлайн"));
    setMinimumSize(1000, 700);
    resize(1180, 800);

    buildUi();

    m_client = new NetworkClient(this);
    connect(m_client, &NetworkClient::connectionReady, this, &MainWindow::handleReady);
    connect(m_client, &NetworkClient::connectionFailed, this,
            &MainWindow::handleConnectionFailure);
    connect(m_client, &NetworkClient::disconnected, this, &MainWindow::handleDisconnected);
    connect(m_client, &NetworkClient::stateReceived, this, &MainWindow::handleState);
    connect(m_client, &NetworkClient::chatReceived, this, &MainWindow::handleChat);
    connect(m_client, &NetworkClient::errorReceived, this, &MainWindow::handleError);
    connect(m_client, &NetworkClient::opponentLeft, this, &MainWindow::handleOpponentLeft);
    connect(m_client, &NetworkClient::leftRoom, this, &MainWindow::handleLeftRoom);

    applyEnvironment();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    auto* root = new QWidget(this);
    root->setObjectName(QStringLiteral("Root"));

    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_stack = new QStackedWidget(root);
    m_connectPage = buildConnectPage();
    m_gamePage = buildGamePage();
    m_stack->addWidget(m_connectPage);
    m_stack->addWidget(m_gamePage);
    m_stack->setCurrentWidget(m_connectPage);

    layout->addWidget(m_stack);
    setCentralWidget(root);
}

QWidget* MainWindow::buildConnectPage()
{
    auto* page = new QWidget;

    auto* outer = new QVBoxLayout(page);
    outer->setContentsMargins(36, 30, 36, 26);
    outer->setSpacing(16);

    auto* header = new QHBoxLayout;
    header->setSpacing(16);

    auto* logo = new QLabel(QStringLiteral("XO"));
    logo->setProperty("role", "logo");
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedSize(58, 58);

    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto* title = new QLabel(QStringLiteral("Крестики-нолики"));
    title->setProperty("role", "appTitle");
    auto* subtitle = new QLabel(QStringLiteral("Онлайн-игра для двоих по сети"));
    subtitle->setProperty("role", "appSubtitle");
    titles->addWidget(title);
    titles->addWidget(subtitle);

    header->addWidget(logo);
    header->addLayout(titles);
    header->addStretch();
    outer->addLayout(header);
    outer->addSpacing(4);

    auto* card = new QFrame;
    card->setProperty("card", true);
    card->setMinimumWidth(560);
    card->setMaximumWidth(680);

    auto* form = new QVBoxLayout(card);
    form->setContentsMargins(28, 26, 28, 26);
    form->setSpacing(10);

    form->addWidget(sectionLabel(QStringLiteral("ВАШЕ ИМЯ")));
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText(QStringLiteral("Как вас зовут?"));
    m_nameEdit->setMaxLength(20);
    form->addWidget(m_nameEdit);
    form->addSpacing(6);

    form->addWidget(sectionLabel(QStringLiteral("СЕРВЕР")));
    auto* serverRow = new QHBoxLayout;
    serverRow->setSpacing(10);
    m_hostEdit = new QLineEdit;
    m_hostEdit->setPlaceholderText(QStringLiteral("Адрес сервера (IP или имя)"));
    m_portSpin = new QSpinBox;
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(ttt::kDefaultPort);
    m_portSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_portSpin->setFixedWidth(112);
    m_portSpin->setToolTip(QStringLiteral("TCP-порт сервера"));
    serverRow->addWidget(m_hostEdit, 1);
    serverRow->addWidget(m_portSpin);
    form->addLayout(serverRow);
    form->addSpacing(4);

    auto* actionRow = new QHBoxLayout;
    actionRow->setSpacing(10);
    m_createButton = new QPushButton(QStringLiteral("Создать игру"));
    m_createButton->setObjectName(QStringLiteral("Primary"));
    m_createButton->setMinimumHeight(44);
    m_createButton->setToolTip(
        QStringLiteral("Запустить сервер на этом компьютере и создать комнату"));
    m_quickButton = new QPushButton(QStringLiteral("Быстрая игра"));
    m_quickButton->setMinimumHeight(44);
    m_quickButton->setToolTip(
        QStringLiteral("Подключиться к серверу и найти случайного соперника"));
    actionRow->addWidget(m_createButton, 1);
    actionRow->addWidget(m_quickButton, 1);
    form->addLayout(actionRow);
    form->addSpacing(6);

    auto* dividerRow = new QHBoxLayout;
    dividerRow->setSpacing(12);
    dividerRow->addWidget(separator(), 1);
    auto* dividerLabel = sectionLabel(QStringLiteral("ИЛИ ВОЙТИ ПО КОДУ"));
    dividerRow->addWidget(dividerLabel);
    dividerRow->addWidget(separator(), 1);
    form->addLayout(dividerRow);

    auto* codeRow = new QHBoxLayout;
    codeRow->setSpacing(10);
    m_codeEdit = new QLineEdit;
    m_codeEdit->setPlaceholderText(QStringLiteral("Например, ABCD"));
    m_codeEdit->setMaxLength(8);
    m_codeEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[A-Za-z0-9]{0,8}$")), m_codeEdit));
    m_joinButton = new QPushButton(QStringLiteral("Войти"));
    m_joinButton->setMinimumWidth(140);
    m_joinButton->setMinimumHeight(44);
    codeRow->addWidget(m_codeEdit, 1);
    codeRow->addWidget(m_joinButton);
    form->addLayout(codeRow);

    m_envHint = new QLabel;
    m_envHint->setProperty("role", "hint");
    m_envHint->setWordWrap(true);
    form->addSpacing(2);
    form->addWidget(m_envHint);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addSpacing(4);

    m_connectStatus = new QLabel(QStringLiteral("Готов к игре"));
    m_connectStatus->setProperty("role", "status");
    m_connectStatus->setAlignment(Qt::AlignCenter);
    m_connectStatus->setMinimumHeight(22);
    outer->addWidget(m_connectStatus);
    outer->addStretch(1);

    connect(m_createButton, &QPushButton::clicked, this, &MainWindow::startHosting);
    connect(m_quickButton, &QPushButton::clicked, this, [this] {
        connectToServer(PendingAction::Quick);
    });

    const auto join = [this] {
        const QString code = m_codeEdit->text().trimmed();
        if (code.isEmpty()) {
            setConnectStatus(QStringLiteral("Введите код комнаты"), true);
            m_codeEdit->setFocus();
            return;
        }
        connectToServer(PendingAction::Join, code);
    };
    connect(m_joinButton, &QPushButton::clicked, this, join);
    connect(m_codeEdit, &QLineEdit::returnPressed, this, join);

    connect(m_codeEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        const QString upper = text.toUpper();
        if (upper != text) {
            const QSignalBlocker blocker(m_codeEdit);
            m_codeEdit->setText(upper);
        }
    });

    connect(m_hostEdit, &QLineEdit::returnPressed, this, [this] {
        connectToServer(PendingAction::Quick);
    });

    return page;
}

QFrame* MainWindow::buildPlayerCard(bool you)
{
    auto* card = new QFrame;
    card->setProperty("card", true);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto* layout = new QHBoxLayout(card);
    layout->setContentsMargins(16, 13, 16, 13);
    layout->setSpacing(12);

    auto* badge = new QLabel;
    badge->setProperty("role", "badge");
    badge->setAlignment(Qt::AlignCenter);
    badge->setFixedSize(48, 48);

    auto* texts = new QVBoxLayout;
    texts->setSpacing(2);
    auto* role = sectionLabel(you ? QStringLiteral("ВЫ")
                                   : QStringLiteral("СОПЕРНИК"));
    auto* name = new QLabel(you ? QStringLiteral("—")
                                : QStringLiteral("Ожидание…"));
    name->setProperty("role", "playerName");
    texts->addWidget(role);
    texts->addWidget(name);

    auto* scoreBox = new QVBoxLayout;
    scoreBox->setSpacing(0);
    auto* score = new QLabel(QStringLiteral("0"));
    score->setProperty("role", "score");
    score->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    auto* scoreCaption = new QLabel(QStringLiteral("ОЧКИ"));
    scoreCaption->setProperty("role", "section");
    scoreCaption->setAlignment(Qt::AlignRight);
    scoreBox->addWidget(score);
    scoreBox->addWidget(scoreCaption);

    layout->addWidget(badge);
    layout->addLayout(texts);
    layout->addStretch(1);
    layout->addLayout(scoreBox);

    if (you) {
        m_youMark = badge;
        m_youName = name;
        m_youScoreLabel = score;
    } else {
        m_opponentMark = badge;
        m_opponentName = name;
        m_opponentScoreLabel = score;
    }

    styleBadge(badge, QString());
    return card;
}

QWidget* MainWindow::buildGamePage()
{
    auto* page = new QWidget;

    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* header = new QHBoxLayout;
    header->setSpacing(12);

    auto* roomChip = new QFrame;
    roomChip->setProperty("card", true);
    auto* roomLayout = new QHBoxLayout(roomChip);
    roomLayout->setContentsMargins(16, 9, 16, 9);
    roomLayout->setSpacing(12);
    roomLayout->addWidget(sectionLabel(QStringLiteral("КОМНАТА")));
    m_roomCodeLabel = new QLabel(QStringLiteral("—"));
    m_roomCodeLabel->setProperty("role", "roomCode");
    m_roomCodeLabel->setMinimumWidth(86);
    roomLayout->addWidget(m_roomCodeLabel);
    m_copyButton = new QPushButton(QStringLiteral("Копировать"));
    m_copyButton->setObjectName(QStringLiteral("Ghost"));
    m_copyButton->setCursor(Qt::PointingHandCursor);
    roomLayout->addWidget(m_copyButton);
    header->addWidget(roomChip);

    m_connectionLabel = new QLabel(QStringLiteral("● Подключено"));
    m_connectionLabel->setProperty("role", "muted");
    header->addWidget(m_connectionLabel);
    header->addStretch();

    auto* leaveButton = new QPushButton(QStringLiteral("Выйти"));
    leaveButton->setObjectName(QStringLiteral("Danger"));
    header->addWidget(leaveButton);

    root->addLayout(header);

    auto* content = new QHBoxLayout;
    content->setSpacing(18);

    auto* left = new QVBoxLayout;
    left->setSpacing(10);

    auto* playersRow = new QHBoxLayout;
    playersRow->setSpacing(12);
    playersRow->addWidget(buildPlayerCard(true), 1);
    playersRow->addWidget(buildPlayerCard(false), 1);
    left->addLayout(playersRow);

    m_statusLabel = new QLabel(QStringLiteral("Ожидание игроков"));
    m_statusLabel->setProperty("role", "turn");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    left->addWidget(m_statusLabel);

    m_statusSub = new QLabel;
    m_statusSub->setProperty("role", "muted");
    m_statusSub->setAlignment(Qt::AlignCenter);
    left->addWidget(m_statusSub);

    auto* boardRow = new QHBoxLayout;
    m_board = new BoardWidget;
    m_board->setMaximumSize(540, 540);
    m_board->setMinimumSize(280, 280);
    boardRow->addStretch(1);
    boardRow->addWidget(m_board, 10);
    boardRow->addStretch(1);
    left->addLayout(boardRow, 1);

    m_waitHint = new QLabel;
    m_waitHint->setProperty("role", "hint");
    m_waitHint->setAlignment(Qt::AlignCenter);
    m_waitHint->setWordWrap(true);
    m_waitHint->hide();
    left->addWidget(m_waitHint);

    auto* rematchRow = new QHBoxLayout;
    rematchRow->addStretch(1);
    m_rematchButton = new QPushButton(QStringLiteral("Ещё раз"));
    m_rematchButton->setObjectName(QStringLiteral("Primary"));
    m_rematchButton->setMinimumWidth(220);
    m_rematchButton->hide();
    rematchRow->addWidget(m_rematchButton);
    rematchRow->addStretch(1);
    left->addLayout(rematchRow);

    content->addLayout(left, 1);

    auto* chatCard = new QFrame;
    chatCard->setProperty("card", true);
    chatCard->setFixedWidth(340);
    auto* chatLayout = new QVBoxLayout(chatCard);
    chatLayout->setContentsMargins(16, 14, 16, 14);
    chatLayout->setSpacing(10);

    auto* chatHeader = new QHBoxLayout;
    chatHeader->addWidget(sectionLabel(QStringLiteral("ЧАТ")));
    chatHeader->addStretch();
    auto* chatOnline = new QLabel(QStringLiteral("● онлайн"));
    chatOnline->setProperty("role", "hint");
    chatHeader->addWidget(chatOnline);
    chatLayout->addLayout(chatHeader);

    m_chatView = new QTextBrowser;
    m_chatView->setOpenExternalLinks(false);
    m_chatView->setOpenLinks(false);
    chatLayout->addWidget(m_chatView, 1);

    auto* inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    m_chatEdit = new QLineEdit;
    m_chatEdit->setPlaceholderText(QStringLiteral("Сообщение…"));
    m_chatEdit->setMaxLength(ttt::kMaxChatLength);
    m_sendButton = new QPushButton(QStringLiteral("→"));
    m_sendButton->setFixedWidth(52);
    m_sendButton->setEnabled(false);
    m_sendButton->setToolTip(QStringLiteral("Отправить сообщение"));
    inputRow->addWidget(m_chatEdit, 1);
    inputRow->addWidget(m_sendButton);
    chatLayout->addLayout(inputRow);

    content->addWidget(chatCard);
    root->addLayout(content, 1);

    connect(leaveButton, &QPushButton::clicked, this, &MainWindow::leaveGame);
    connect(m_copyButton, &QPushButton::clicked, this, &MainWindow::copyRoomCode);
    connect(m_rematchButton, &QPushButton::clicked, this, [this] {
        if (m_phase != QLatin1String("round_finished"))
            return;
        m_client->requestRematch();
        m_rematchButton->setEnabled(false);
        m_rematchButton->setText(QStringLiteral("Ждём соперника…"));
    });

    connect(m_chatEdit, &QLineEdit::returnPressed, this, &MainWindow::sendChatFromInput);
    connect(m_sendButton, &QPushButton::clicked, this, &MainWindow::sendChatFromInput);
    connect(m_chatEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        m_sendButton->setEnabled(!text.trimmed().isEmpty());
    });

    connect(m_board, &BoardWidget::cellClicked, this, [this](int index) {
        if (m_client && m_phase == QLatin1String("playing") && m_turn == m_myMark)
            m_client->sendMove(index);
    });

    return page;
}

void MainWindow::applyEnvironment()
{
    const ttt::ClientSettings settings = ttt::loadClientSettings();

    m_nameEdit->setText(settings.playerName);
    m_hostEdit->setText(settings.host);
    m_portSpin->setValue(settings.port);
    m_codeEdit->setText(settings.roomCode);
    m_autoConnect = settings.autoConnect;

    updateEnvironmentHint();
    setConnectStatus(QStringLiteral("Готов к игре"));

    const QString autoHost = qEnvironmentVariable("TTT_AUTOHOST").trimmed().toLower();
    if (autoHost == QLatin1String("1") || autoHost == QLatin1String("true")) {
        QTimer::singleShot(300, this, &MainWindow::startHosting);
        return;
    }

    if (m_autoConnect)
        QTimer::singleShot(400, this, &MainWindow::autoConnectIfRequested);
}

void MainWindow::updateEnvironmentHint()
{
    const ttt::ClientSettings settings = ttt::loadClientSettings();

    QString text = QStringLiteral(
        "Параметры можно задать переменными окружения: TTT_SERVER_HOST, "
        "TTT_SERVER_PORT, TTT_PLAYER_NAME, TTT_ROOM, TTT_AUTOCONNECT, "
        "TTT_AUTOHOST.");

    QStringList sources;
    if (!settings.hostSource.isEmpty())
        sources << QStringLiteral("хост %1").arg(settings.host);
    if (!settings.portSource.isEmpty())
        sources << QStringLiteral("порт %1").arg(settings.port);
    if (!settings.nameSource.isEmpty())
        sources << QStringLiteral("имя «%1»").arg(settings.playerName);
    if (!settings.roomCode.isEmpty())
        sources << QStringLiteral("комната %1").arg(settings.roomCode);
    if (settings.autoConnect)
        sources << QStringLiteral("автоподключение");

    if (!sources.isEmpty())
        text += QStringLiteral("\nЗагружено из окружения: %1.").arg(sources.join(QStringLiteral(", ")));

    m_envHint->setText(text);
}

void MainWindow::autoConnectIfRequested()
{
    if (!m_autoConnect || m_gameVisible)
        return;

    if (!m_codeEdit->text().trimmed().isEmpty())
        connectToServer(PendingAction::Join, m_codeEdit->text().trimmed());
    else
        connectToServer(PendingAction::Quick);
}

void MainWindow::startHosting()
{
    const QString name = m_nameEdit->text().simplified();
    if (name.isEmpty()) {
        setConnectStatus(QStringLiteral("Введите имя"), true);
        m_nameEdit->setFocus();
        return;
    }

    m_playerName = name.left(ttt::kMaxNameLength);
    stopHosting();
    m_client->disconnectFromServer();

    m_server = new GameServer(this);
    connect(m_server, &GameServer::logMessage, this, [](const QString& line) {
        qInfo().noquote() << "[host]" << line;
    });

    const quint16 requested = static_cast<quint16>(m_portSpin->value());
    if (!m_server->start(requested)) {
        const QString error = m_server->lastError();
        m_server->deleteLater();
        m_server = nullptr;
        setConnectStatus(
            QStringLiteral("Не удалось запустить сервер на порту %1: %2. "
                           "Возможно, порт занят — попробуйте другой.")
                .arg(requested)
                .arg(error),
            true);
        return;
    }

    m_hosting = true;
    setConnectBusy(true);
    setConnectStatus(QStringLiteral("Сервер запущен на порту %1. Подключаемся…")
                         .arg(m_server->port()));

    m_pendingAction = PendingAction::Create;
    m_client->connectToServer(QStringLiteral("127.0.0.1"), m_server->port(), m_playerName);
}

void MainWindow::connectToServer(PendingAction action, const QString& code)
{
    const QString name = m_nameEdit->text().simplified();
    if (name.isEmpty()) {
        setConnectStatus(QStringLiteral("Введите имя"), true);
        m_nameEdit->setFocus();
        return;
    }

    const QString host = m_hostEdit->text().trimmed();
    if (host.isEmpty()) {
        setConnectStatus(QStringLiteral("Введите адрес сервера"), true);
        m_hostEdit->setFocus();
        return;
    }

    m_playerName = name.left(ttt::kMaxNameLength);
    stopHosting();
    m_client->disconnectFromServer();

    m_pendingAction = action;
    m_pendingCode = code.trimmed().toUpper();

    setConnectBusy(true);
    if (action == PendingAction::Join)
        setConnectStatus(QStringLiteral("Подключаемся к комнате %1 на %2:%3…")
                             .arg(m_pendingCode, host)
                             .arg(m_portSpin->value()));
    else
        setConnectStatus(QStringLiteral("Подключаемся к серверу %1:%2…")
                             .arg(host)
                             .arg(m_portSpin->value()));

    m_client->connectToServer(host, static_cast<quint16>(m_portSpin->value()),
                              m_playerName);
}

void MainWindow::stopHosting()
{
    if (!m_server) {
        m_hosting = false;
        return;
    }

    m_server->stop();
    m_server->deleteLater();
    m_server = nullptr;
    m_hosting = false;
}

void MainWindow::handleReady(const QString& id, const QString& name,
                             const QString& serverVersion)
{
    m_clientId = id;
    m_playerName = name;

    const PendingAction action = m_pendingAction;
    m_pendingAction = PendingAction::None;

    setConnectStatus(
        QStringLiteral("Подключено к серверу (версия %1).").arg(serverVersion));

    switch (action) {
    case PendingAction::Create:
        m_client->createRoom();
        break;
    case PendingAction::Quick:
        m_client->quickPlay();
        break;
    case PendingAction::Join:
        m_client->joinRoom(m_pendingCode);
        break;
    case PendingAction::None:
        setConnectBusy(false);
        break;
    }
}

void MainWindow::handleState(const QJsonObject& state)
{
    m_roomCode = state.value(QStringLiteral("code")).toString();
    m_phase = state.value(QStringLiteral("phase")).toString();
    m_turn = state.value(QStringLiteral("turn")).toString();
    m_winner = state.value(QStringLiteral("winner")).toString();
    m_myMark = state.value(QStringLiteral("you")).toString();
    m_round = state.value(QStringLiteral("round")).toInt();
    m_youReady = state.value(QStringLiteral("youReady")).toBool();
    m_opponentReady = state.value(QStringLiteral("opponentReady")).toBool();

    if (!m_gameVisible)
        showGamePage();

    m_roomCodeLabel->setText(m_roomCode.isEmpty() ? QStringLiteral("—") : m_roomCode);

    QVector<int> cells(9, 0);
    const QJsonArray boardArray = state.value(QStringLiteral("board")).toArray();
    for (int i = 0; i < cells.size() && i < boardArray.size(); ++i)
        cells[i] = boardArray.at(i).toInt(0);

    QVector<int> winningLine;
    const QJsonArray lineArray = state.value(QStringLiteral("winningLine")).toArray();
    for (const QJsonValue& value : lineArray) {
        const int index = value.toInt(-1);
        if (index >= 0 && index < 9)
            winningLine.append(index);
    }

    m_board->setMyMark(m_myMark == QLatin1String("O") ? 2 : 1);
    m_board->setBoard(cells);
    m_board->setWinningLine(winningLine);
    m_board->setLastMove(state.value(QStringLiteral("lastMove")).toInt(-1));

    updatePlayerCards(state);
    updateStatus(state);
    updateRematchButton();
    updateBoardEnabled();

    setWindowTitle(QStringLiteral("Крестики-нолики • комната %1").arg(m_roomCode));
}

void MainWindow::updatePlayerCards(const QJsonObject& state)
{
    m_youScore = 0;
    m_opponentScore = 0;
    m_opponentConnected = false;

    QString opponentMark;
    QString opponentName;

    const QJsonArray players = state.value(QStringLiteral("players")).toArray();
    for (const QJsonValue& value : players) {
        const QJsonObject player = value.toObject();
        const QString mark = player.value(QStringLiteral("mark")).toString();
        const int score = player.value(QStringLiteral("score")).toInt();
        const bool connected = player.value(QStringLiteral("connected")).toBool();

        if (mark == m_myMark) {
            m_youScore = score;
            const QString name = player.value(QStringLiteral("name")).toString();
            if (!name.isEmpty())
                m_youName->setText(name);
        } else {
            m_opponentScore = score;
            m_opponentConnected = connected;
            opponentMark = mark;
            opponentName = player.value(QStringLiteral("name")).toString();
        }
    }

    styleBadge(m_youMark, m_myMark);
    m_youScoreLabel->setText(QString::number(m_youScore));

    if (m_opponentConnected && !opponentName.isEmpty()) {
        m_opponentName->setText(opponentName);
        styleBadge(m_opponentMark, opponentMark);
        m_opponentScoreLabel->setText(QString::number(m_opponentScore));
    } else {
        m_opponentName->setText(QStringLiteral("Ожидание соперника…"));
        styleBadge(m_opponentMark, QString());
        m_opponentScoreLabel->setText(QStringLiteral("0"));
    }
}

void MainWindow::updateStatus(const QJsonObject& state)
{
    Q_UNUSED(state);
    m_statusSub->setStyleSheet(QString());

    const QString scoreText = QStringLiteral("Раунд %1  •  Счёт  %2 : %3")
                                  .arg(m_round)
                                  .arg(m_youScore)
                                  .arg(m_opponentScore);

    if (m_phase == QLatin1String("waiting")) {
        m_statusLabel->setText(QStringLiteral("Ожидание соперника"));
        m_statusLabel->setStyleSheet(statusColor(QStringLiteral("#93a4c1")));
        m_statusSub->setText(QStringLiteral("Код комнаты: %1").arg(m_roomCode));

        QString hint = QStringLiteral("Поделитесь кодом комнаты с другом.");
        if (m_hosting) {
            const QString address = serverAddressHint();
            if (!address.isEmpty()) {
                hint = QStringLiteral("Ваш сервер: %1\nДрузья подключаются по этому адресу "
                                      "и вводят код комнаты.")
                           .arg(address);
            }
        }
        m_waitHint->setText(hint);
        m_waitHint->show();
        return;
    }

    if (m_phase == QLatin1String("playing")) {
        const bool myTurn = (m_turn == m_myMark);
        m_statusLabel->setText(myTurn ? QStringLiteral("Ваш ход")
                                      : QStringLiteral("Ход соперника"));
        m_statusLabel->setStyleSheet(
            statusColor(myTurn ? QStringLiteral("#38bdf8") : QStringLiteral("#93a4c1")));
        m_statusSub->setText(scoreText);
        m_waitHint->hide();
        return;
    }

    if (m_phase == QLatin1String("round_finished")) {
        if (m_winner.isEmpty()) {
            m_statusLabel->setText(QStringLiteral("Ничья"));
            m_statusLabel->setStyleSheet(statusColor(QStringLiteral("#fbbf24")));
        } else if (m_winner == m_myMark) {
            m_statusLabel->setText(QStringLiteral("Вы победили!"));
            m_statusLabel->setStyleSheet(statusColor(QStringLiteral("#4ade80")));
        } else {
            m_statusLabel->setText(QStringLiteral("Соперник победил"));
            m_statusLabel->setStyleSheet(statusColor(QStringLiteral("#f87171")));
        }

        m_statusSub->setText(scoreText);

        QString hint;
        if (m_youReady)
            hint = QStringLiteral("Вы готовы. Ждём соперника…");
        else if (m_opponentReady)
            hint = QStringLiteral("Соперник готов. Нажмите «Ещё раз».");
        else
            hint = QStringLiteral("Нажмите «Ещё раз», чтобы начать новый раунд.");
        m_waitHint->setText(hint);
        m_waitHint->show();
        return;
    }

    m_statusLabel->setText(QStringLiteral("Ожидание игроков"));
    m_statusLabel->setStyleSheet(statusColor(QStringLiteral("#93a4c1")));
    m_statusSub->clear();
    m_waitHint->hide();
}

void MainWindow::updateRematchButton()
{
    if (m_phase != QLatin1String("round_finished")) {
        m_rematchButton->hide();
        return;
    }

    m_rematchButton->show();
    m_rematchButton->setEnabled(!m_youReady);

    if (m_youReady)
        m_rematchButton->setText(QStringLiteral("Ждём соперника…"));
    else if (m_opponentReady)
        m_rematchButton->setText(QStringLiteral("Ещё раз (соперник готов)"));
    else
        m_rematchButton->setText(QStringLiteral("Ещё раз"));
}

void MainWindow::updateBoardEnabled()
{
    const bool myTurn = (m_phase == QLatin1String("playing") && m_turn == m_myMark
                         && !m_myMark.isEmpty());
    m_board->setInteractive(myTurn);
}

void MainWindow::handleChat(const QJsonObject& chat)
{
    const QString text = chat.value(QStringLiteral("text")).toString();
    if (chat.value(QStringLiteral("system")).toBool()) {
        appendSystemChat(text);
        return;
    }

    const bool own = (chat.value(QStringLiteral("sender")).toString() == m_clientId);
    appendChatBubble(chat.value(QStringLiteral("from")).toString(),
                     chat.value(QStringLiteral("mark")).toString(), text, own);
}

void MainWindow::handleError(const QString& code, const QString& message)
{
    Q_UNUSED(code);

    if (!m_gameVisible) {
        m_client->disconnectFromServer();
        stopHosting();
        showConnectPage(message.isEmpty() ? QStringLiteral("Сервер вернул ошибку")
                                          : message,
                        true);
        return;
    }

    appendSystemChat(QStringLiteral("Ошибка: %1").arg(message));
    m_statusSub->setText(message);
    m_statusSub->setStyleSheet(statusColor(QStringLiteral("#f87171")));
}

void MainWindow::handleConnectionFailure(const QString& reason)
{
    m_pendingAction = PendingAction::None;
    stopHosting();
    showConnectPage(reason, true);
}

void MainWindow::handleDisconnected(const QString& reason)
{
    if (m_leaving)
        return;

    m_pendingAction = PendingAction::None;
    stopHosting();
    showConnectPage(reason, true);
}

void MainWindow::handleOpponentLeft(const QString& message)
{
    m_client->disconnectFromServer();
    stopHosting();
    showConnectPage(message.isEmpty() ? QStringLiteral("Соперник покинул игру")
                                      : message);
}

void MainWindow::handleLeftRoom()
{
    m_client->disconnectFromServer();
    stopHosting();
    showConnectPage(QStringLiteral("Вы покинули комнату"));
}

void MainWindow::showConnectPage(const QString& message, bool error)
{
    m_gameVisible = false;
    m_stack->setCurrentWidget(m_connectPage);
    setConnectBusy(false);
    resetGameUi();

    m_pendingAction = PendingAction::None;
    m_pendingCode.clear();
    m_clientId.clear();

    setConnectStatus(message.isEmpty() ? QStringLiteral("Готов к игре") : message, error);
    setWindowTitle(QStringLiteral("Крестики-нолики онлайн"));
}

void MainWindow::showGamePage()
{
    m_gameVisible = true;
    m_stack->setCurrentWidget(m_gamePage);
    setConnectBusy(false);

    m_chatView->clear();
    m_connectionLabel->setText(QStringLiteral("● Подключено"));
    m_connectionLabel->setStyleSheet(statusColor(QStringLiteral("#4ade80")));
    m_chatEdit->setFocus();
}

void MainWindow::resetGameUi()
{
    m_phase.clear();
    m_turn.clear();
    m_winner.clear();
    m_myMark.clear();
    m_roomCode.clear();
    m_round = 0;
    m_youScore = 0;
    m_opponentScore = 0;
    m_youReady = false;
    m_opponentReady = false;
    m_opponentConnected = false;

    if (m_board) {
        m_board->setBoard(QVector<int>(9, 0));
        m_board->setWinningLine({});
        m_board->setLastMove(-1);
        m_board->setInteractive(false);
    }

    if (m_chatView)
        m_chatView->clear();
    if (m_chatEdit) {
        m_chatEdit->clear();
        m_sendButton->setEnabled(false);
    }

    if (m_roomCodeLabel)
        m_roomCodeLabel->setText(QStringLiteral("—"));
    if (m_youName) {
        m_youName->setText(QStringLiteral("—"));
        m_youScoreLabel->setText(QStringLiteral("0"));
        styleBadge(m_youMark, QString());
        styleBadge(m_opponentMark, QString());
        m_opponentName->setText(QStringLiteral("Ожидание…"));
        m_opponentScoreLabel->setText(QStringLiteral("0"));
        m_statusLabel->setText(QStringLiteral("Ожидание игроков"));
        m_statusLabel->setStyleSheet(statusColor(QStringLiteral("#93a4c1")));
        m_statusSub->clear();
        m_statusSub->setStyleSheet(QString());
        m_waitHint->clear();
        m_waitHint->hide();
        m_rematchButton->hide();
    }

    if (m_connectionLabel) {
        m_connectionLabel->setText(QStringLiteral("● Не подключено"));
        m_connectionLabel->setStyleSheet(statusColor(QStringLiteral("#93a4c1")));
    }

    if (m_copyButton)
        m_copyButton->setText(QStringLiteral("Копировать"));
}

void MainWindow::leaveGame()
{
    if (m_leaving)
        return;

    m_leaving = true;
    m_client->disconnectFromServer();
    stopHosting();
    showConnectPage(QStringLiteral("Вы вышли из игры"));
    m_leaving = false;
}

void MainWindow::sendChatFromInput()
{
    const QString text = m_chatEdit->text().trimmed();
    if (text.isEmpty())
        return;

    m_client->sendChat(text);
    m_chatEdit->clear();
    m_chatEdit->setFocus();
}

void MainWindow::appendSystemChat(const QString& text)
{
    const QString html =
        QStringLiteral("<div style=\"color:#7c8ba1; font-style:italic; "
                       "text-align:center; margin:7px 0;\">%1</div>")
            .arg(text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>")));
    m_chatView->append(html);
    m_chatView->verticalScrollBar()->setValue(m_chatView->verticalScrollBar()->maximum());
}

void MainWindow::appendChatBubble(const QString& author, const QString& mark,
                                  const QString& text, bool own)
{
    const QString color = own ? QStringLiteral("#38bdf8") : QStringLiteral("#fbbf24");
    const QString name = own ? QStringLiteral("Вы") : author;
    const QString who = mark.isEmpty()
        ? name
        : QStringLiteral("%1  ·  %2").arg(name, mark);

    const QString html =
        QStringLiteral("<div style=\"margin:8px 0;\">"
                       "<span style=\"color:%1; font-weight:700;\">%2</span><br>"
                       "<span style=\"color:#dbe6f7;\">%3</span></div>")
            .arg(color, who.toHtmlEscaped(),
                 text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>")));

    m_chatView->append(html);
    m_chatView->verticalScrollBar()->setValue(m_chatView->verticalScrollBar()->maximum());
}

void MainWindow::setConnectStatus(const QString& text, bool error)
{
    m_connectStatus->setText(text);
    m_connectStatus->setStyleSheet(
        statusColor(error ? QStringLiteral("#f87171") : QStringLiteral("#93a4c1")));
}

void MainWindow::setConnectBusy(bool busy)
{
    const QList<QWidget*> widgets = {
        m_nameEdit, m_hostEdit, m_portSpin, m_codeEdit,
        m_createButton, m_quickButton, m_joinButton
    };
    for (QWidget* widget : widgets)
        widget->setEnabled(!busy);
}

void MainWindow::copyRoomCode()
{
    if (m_roomCode.isEmpty())
        return;

    QGuiApplication::clipboard()->setText(m_roomCode);
    m_copyButton->setText(QStringLiteral("Скопировано"));
    QTimer::singleShot(1500, this, [this] {
        if (m_copyButton)
            m_copyButton->setText(QStringLiteral("Копировать"));
    });
}

QString MainWindow::localAddresses() const
{
    QStringList addresses;
    const QList<QHostAddress> all = QNetworkInterface::allAddresses();
    for (const QHostAddress& address : all) {
        if (address.protocol() != QAbstractSocket::IPv4Protocol)
            continue;
        if (address.isLoopback())
            continue;
        const QString text = address.toString();
        if (text.startsWith(QLatin1String("169.254.")))
            continue;
        if (!addresses.contains(text))
            addresses.append(text);
    }
    addresses.sort();
    return addresses.join(QStringLiteral(", "));
}

QString MainWindow::serverAddressHint() const
{
    if (!m_hosting || !m_server)
        return QString();

    QString address = localAddresses();
    if (address.isEmpty())
        address = QStringLiteral("127.0.0.1");
    return QStringLiteral("%1 (порт %2)").arg(address).arg(m_server->port());
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    m_leaving = true;
    m_client->disconnectFromServer();
    stopHosting();
    event->accept();
}

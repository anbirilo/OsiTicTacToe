#pragma once

#include <QJsonObject>
#include <QMainWindow>
#include <QString>

class QCloseEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTextBrowser;
class QWidget;
class QFrame;
class BoardWidget;

namespace ttt {
class GameServer;
class NetworkClient;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    enum class PendingAction {
        None,
        Create,
        Quick,
        Join
    };

    void buildUi();
    QWidget* buildConnectPage();
    QWidget* buildGamePage();
    QFrame* buildPlayerCard(bool you);

    void applyEnvironment();
    void updateEnvironmentHint();
    void autoConnectIfRequested();

    void startHosting();
    void connectToServer(PendingAction action, const QString& code = QString());
    void stopHosting();

    void handleReady(const QString& id, const QString& name, const QString& serverVersion);
    void handleState(const QJsonObject& state);
    void handleChat(const QJsonObject& chat);
    void handleError(const QString& code, const QString& message);
    void handleConnectionFailure(const QString& reason);
    void handleDisconnected(const QString& reason);
    void handleOpponentLeft(const QString& message);
    void handleLeftRoom();

    void showConnectPage(const QString& message = QString(), bool error = false);
    void showGamePage();
    void resetGameUi();
    void leaveGame();
    void sendChatFromInput();
    void updateBoardEnabled();
    void updatePlayerCards(const QJsonObject& state);
    void updateStatus(const QJsonObject& state);
    void updateRematchButton();
    void appendSystemChat(const QString& text);
    void appendChatBubble(const QString& author, const QString& mark,
                          const QString& text, bool own);
    void setConnectStatus(const QString& text, bool error = false);
    void setConnectBusy(bool busy);
    void copyRoomCode();
    QString localAddresses() const;
    QString serverAddressHint() const;

    // --- connect page ---
    QWidget* m_connectPage = nullptr;
    QLineEdit* m_nameEdit = nullptr;
    QLineEdit* m_hostEdit = nullptr;
    QLineEdit* m_codeEdit = nullptr;
    QSpinBox* m_portSpin = nullptr;
    QPushButton* m_createButton = nullptr;
    QPushButton* m_quickButton = nullptr;
    QPushButton* m_joinButton = nullptr;
    QLabel* m_connectStatus = nullptr;
    QLabel* m_envHint = nullptr;

    // --- game page ---
    QWidget* m_gamePage = nullptr;
    QLabel* m_roomCodeLabel = nullptr;
    QLabel* m_connectionLabel = nullptr;
    QLabel* m_youName = nullptr;
    QLabel* m_youMark = nullptr;
    QLabel* m_youScoreLabel = nullptr;
    QLabel* m_opponentName = nullptr;
    QLabel* m_opponentMark = nullptr;
    QLabel* m_opponentScoreLabel = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_statusSub = nullptr;
    QLabel* m_waitHint = nullptr;
    BoardWidget* m_board = nullptr;
    QPushButton* m_rematchButton = nullptr;
    QPushButton* m_copyButton = nullptr;
    QTextBrowser* m_chatView = nullptr;
    QLineEdit* m_chatEdit = nullptr;
    QPushButton* m_sendButton = nullptr;

    ttt::NetworkClient* m_client = nullptr;
    ttt::GameServer* m_server = nullptr;

    QStackedWidget* m_stack = nullptr;
    PendingAction m_pendingAction = PendingAction::None;
    QString m_pendingCode;
    QString m_clientId;
    QString m_playerName;
    QString m_roomCode;
    QString m_myMark;
    QString m_phase;
    QString m_turn;
    QString m_winner;
    bool m_youReady = false;
    bool m_opponentReady = false;
    bool m_opponentConnected = false;
    int m_round = 0;
    int m_youScore = 0;
    int m_opponentScore = 0;
    bool m_hosting = false;
    bool m_autoConnect = false;
    bool m_gameVisible = false;
    bool m_leaving = false;
};

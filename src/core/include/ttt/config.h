#pragma once

#include "ttt/version.h"

#include <QProcessEnvironment>
#include <QString>

namespace ttt {

/// Settings of the GUI client, normally taken from environment variables.
struct ClientSettings
{
    QString host = QStringLiteral("127.0.0.1");
    quint16 port = kDefaultPort;
    QString playerName;
    QString roomCode;
    bool autoConnect = false;

    // Raw values are kept for diagnostics in the UI.
    QString hostSource;
    QString portSource;
    QString nameSource;
};

/// Settings of the dedicated server.
struct ServerSettings
{
    quint16 port = kDefaultPort;
    QString bindAddress = QStringLiteral("0.0.0.0");
};

QString defaultPlayerName(const QProcessEnvironment& env);

/// Reads TTT_SERVER_HOST, TTT_SERVER_PORT, TTT_PLAYER_NAME, TTT_ROOM and
/// TTT_AUTOCONNECT. Invalid values silently fall back to defaults.
ClientSettings loadClientSettings(const QProcessEnvironment& env =
                                      QProcessEnvironment::systemEnvironment());

/// Reads TTT_SERVER_PORT and TTT_SERVER_BIND.
ServerSettings loadServerSettings(const QProcessEnvironment& env =
                                      QProcessEnvironment::systemEnvironment());

} // namespace ttt

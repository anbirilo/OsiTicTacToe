#include "ttt/config.h"

namespace ttt {
namespace {

quint16 parsePort(const QString& raw, quint16 fallback)
{
    bool ok = false;
    const int value = raw.trimmed().toInt(&ok);
    if (!ok || value < 1 || value > 65535)
        return fallback;
    return static_cast<quint16>(value);
}

bool parseBool(const QString& raw)
{
    const QString value = raw.trimmed().toLower();
    return value == QLatin1String("1") || value == QLatin1String("true")
        || value == QLatin1String("yes") || value == QLatin1String("on");
}

QString readEnv(const QProcessEnvironment& env, const char* key)
{
    return env.value(QString::fromLatin1(key)).trimmed();
}

} // namespace

QString defaultPlayerName(const QProcessEnvironment& env)
{
    QString name = readEnv(env, "TTT_PLAYER_NAME");
    if (name.isEmpty())
        name = readEnv(env, "USERNAME"); // Windows
    if (name.isEmpty())
        name = readEnv(env, "USER");     // Linux / macOS
    if (name.isEmpty())
        name = QStringLiteral("Игрок");

    if (name.size() > kMaxNameLength)
        name.truncate(kMaxNameLength);
    return name;
}

ClientSettings loadClientSettings(const QProcessEnvironment& env)
{
    ClientSettings settings;

    settings.hostSource = readEnv(env, "TTT_SERVER_HOST");
    if (!settings.hostSource.isEmpty())
        settings.host = settings.hostSource;

    settings.portSource = readEnv(env, "TTT_SERVER_PORT");
    settings.port = parsePort(settings.portSource, kDefaultPort);

    settings.nameSource = readEnv(env, "TTT_PLAYER_NAME");
    settings.playerName = defaultPlayerName(env);

    settings.roomCode = readEnv(env, "TTT_ROOM").toUpper();
    settings.autoConnect = parseBool(readEnv(env, "TTT_AUTOCONNECT"));

    return settings;
}

ServerSettings loadServerSettings(const QProcessEnvironment& env)
{
    ServerSettings settings;

    settings.port = parsePort(readEnv(env, "TTT_SERVER_PORT"), kDefaultPort);

    const QString bind = readEnv(env, "TTT_SERVER_BIND");
    if (!bind.isEmpty())
        settings.bindAddress = bind;

    return settings;
}

} // namespace ttt

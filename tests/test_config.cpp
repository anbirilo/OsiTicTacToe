#include "ttt/config.h"

#include <QtTest>

using namespace ttt;

namespace {

QProcessEnvironment envWith(const QHash<QString, QString>& values)
{
    QProcessEnvironment env; // do not inherit the real environment
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
        env.insert(it.key(), it.value());
    return env;
}

} // namespace

class TestConfig : public QObject
{
    Q_OBJECT

private slots:
    void clientDefaults();
    void clientCustom();
    void clientInvalidPort();
    void playerNameFallbacks();
    void nameIsTruncated();
    void autoConnectFlags_data();
    void autoConnectFlags();
    void serverSettings();
};

void TestConfig::clientDefaults()
{
    const ClientSettings settings = loadClientSettings(envWith({}));
    QCOMPARE(settings.host, QStringLiteral("127.0.0.1"));
    QCOMPARE(settings.port, quint16(4242));
    QCOMPARE(settings.playerName, QStringLiteral("Игрок"));
    QVERIFY(settings.roomCode.isEmpty());
    QVERIFY(!settings.autoConnect);
}

void TestConfig::clientCustom()
{
    QHash<QString, QString> values;
    values.insert(QStringLiteral("TTT_SERVER_HOST"), QStringLiteral("  play.example.org "));
    values.insert(QStringLiteral("TTT_SERVER_PORT"), QStringLiteral("5555"));
    values.insert(QStringLiteral("TTT_PLAYER_NAME"), QStringLiteral("  Алиса  "));
    values.insert(QStringLiteral("TTT_ROOM"), QStringLiteral(" abcd "));
    values.insert(QStringLiteral("TTT_AUTOCONNECT"), QStringLiteral("true"));

    const ClientSettings settings = loadClientSettings(envWith(values));
    QCOMPARE(settings.host, QStringLiteral("play.example.org"));
    QCOMPARE(settings.port, quint16(5555));
    QCOMPARE(settings.playerName, QStringLiteral("Алиса"));
    QCOMPARE(settings.roomCode, QStringLiteral("ABCD"));
    QVERIFY(settings.autoConnect);
}

void TestConfig::clientInvalidPort()
{
    const char* invalid[] = {"0", "65536", "99999", "-5", "abc", ""};
    for (const char* value : invalid) {
        QHash<QString, QString> values;
        values.insert(QStringLiteral("TTT_SERVER_PORT"), QString::fromLatin1(value));
        const ClientSettings settings = loadClientSettings(envWith(values));
        QCOMPARE(settings.port, quint16(4242));
    }

    QHash<QString, QString> valid;
    valid.insert(QStringLiteral("TTT_SERVER_PORT"), QStringLiteral("1"));
    QCOMPARE(loadClientSettings(envWith(valid)).port, quint16(1));
    valid.insert(QStringLiteral("TTT_SERVER_PORT"), QStringLiteral("65535"));
    QCOMPARE(loadClientSettings(envWith(valid)).port, quint16(65535));
}

void TestConfig::playerNameFallbacks()
{
    QHash<QString, QString> values;
    values.insert(QStringLiteral("USERNAME"), QStringLiteral("windows-user"));
    QCOMPARE(defaultPlayerName(envWith(values)), QStringLiteral("windows-user"));

    values.clear();
    values.insert(QStringLiteral("USER"), QStringLiteral("linux-user"));
    QCOMPARE(defaultPlayerName(envWith(values)), QStringLiteral("linux-user"));

    values.clear();
    values.insert(QStringLiteral("TTT_PLAYER_NAME"), QStringLiteral("  "));
    values.insert(QStringLiteral("USER"), QStringLiteral("fallback"));
    QCOMPARE(defaultPlayerName(envWith(values)), QStringLiteral("fallback"));
}

void TestConfig::nameIsTruncated()
{
    QHash<QString, QString> values;
    values.insert(QStringLiteral("TTT_PLAYER_NAME"),
                  QStringLiteral("abcdefghijklmnopqrstuvwxyz0123456789"));
    const ClientSettings settings = loadClientSettings(envWith(values));
    QCOMPARE(settings.playerName.size(), kMaxNameLength);
    QVERIFY(settings.playerName.startsWith(QStringLiteral("abcdefghij")));
}

void TestConfig::autoConnectFlags_data()
{
    QTest::addColumn<QString>("value");
    QTest::addColumn<bool>("expected");

    QTest::newRow("1") << QStringLiteral("1") << true;
    QTest::newRow("true") << QStringLiteral("true") << true;
    QTest::newRow("TRUE") << QStringLiteral("TRUE") << true;
    QTest::newRow("yes") << QStringLiteral("yes") << true;
    QTest::newRow("on") << QStringLiteral("on") << true;
    QTest::newRow("0") << QStringLiteral("0") << false;
    QTest::newRow("no") << QStringLiteral("no") << false;
    QTest::newRow("empty") << QString() << false;
}

void TestConfig::autoConnectFlags()
{
    QFETCH(QString, value);
    QFETCH(bool, expected);

    QHash<QString, QString> values;
    values.insert(QStringLiteral("TTT_AUTOCONNECT"), value);
    QCOMPARE(loadClientSettings(envWith(values)).autoConnect, expected);
}

void TestConfig::serverSettings()
{
    const ServerSettings defaults = loadServerSettings(envWith({}));
    QCOMPARE(defaults.port, quint16(4242));
    QCOMPARE(defaults.bindAddress, QStringLiteral("0.0.0.0"));

    QHash<QString, QString> values;
    values.insert(QStringLiteral("TTT_SERVER_PORT"), QStringLiteral("7000"));
    values.insert(QStringLiteral("TTT_SERVER_BIND"), QStringLiteral("127.0.0.1"));
    const ServerSettings custom = loadServerSettings(envWith(values));
    QCOMPARE(custom.port, quint16(7000));
    QCOMPARE(custom.bindAddress, QStringLiteral("127.0.0.1"));

    values.insert(QStringLiteral("TTT_SERVER_PORT"), QStringLiteral("oops"));
    QCOMPARE(loadServerSettings(envWith(values)).port, quint16(4242));
}

QTEST_GUILESS_MAIN(TestConfig)
#include "test_config.moc"

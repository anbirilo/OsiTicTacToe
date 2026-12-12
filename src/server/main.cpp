#include "game_server.h"
#include "ttt/config.h"
#include "ttt/version.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QHostAddress>
#include <QNetworkInterface>

#include <cstdio>

namespace {

QStringList localIpv4Addresses()
{
    QStringList addresses;
    const QList<QHostAddress> all = QNetworkInterface::allAddresses();
    for (const QHostAddress& address : all) {
        if (address.protocol() != QAbstractSocket::IPv4Protocol)
            continue;
        if (address.isLoopback())
            continue;
        addresses.append(address.toString());
    }
    addresses.sort();
    return addresses;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QString::fromLatin1(ttt::kAppName) + QStringLiteral("-server"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(ttt::kAppVersion));
    QCoreApplication::setOrganizationName(QStringLiteral("OSI"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Сервер онлайн-игры «Крестики-нолики».\n"
                       "Порт и адрес также можно задать переменными окружения "
                       "TTT_SERVER_PORT и TTT_SERVER_BIND."));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption portOption({QStringLiteral("p"), QStringLiteral("port")},
                                  QStringLiteral("TCP-порт для прослушивания"),
                                  QStringLiteral("port"));
    QCommandLineOption bindOption({QStringLiteral("b"), QStringLiteral("bind")},
                                  QStringLiteral("Адрес для прослушивания"),
                                  QStringLiteral("address"));
    parser.addOption(portOption);
    parser.addOption(bindOption);
    parser.process(app);

    const ttt::ServerSettings settings = ttt::loadServerSettings();
    quint16 port = settings.port;
    QString bind = settings.bindAddress;

    if (parser.isSet(portOption)) {
        bool ok = false;
        const uint value = parser.value(portOption).toUInt(&ok);
        if (!ok || value < 1 || value > 65535) {
            std::fprintf(stderr, "Invalid port: %s\n",
                         qPrintable(parser.value(portOption)));
            return 2;
        }
        port = static_cast<quint16>(value);
    }
    if (parser.isSet(bindOption))
        bind = parser.value(bindOption);

    QHostAddress bindAddress(bind);
    if (bindAddress.isNull())
        bindAddress = QHostAddress::AnyIPv4;

    ttt::GameServer server;
    QObject::connect(&server, &ttt::GameServer::logMessage, &app,
                     [](const QString& line) { qInfo().noquote() << line; });

    if (!server.start(port, bindAddress)) {
        std::fprintf(stderr, "Server failed to start: %s\n",
                     qPrintable(server.lastError()));
        return 1;
    }

    qInfo().noquote() << QStringLiteral("=== %1 server %2 ===")
                             .arg(QString::fromLatin1(ttt::kAppName),
                                  QString::fromLatin1(ttt::kServerVersion));
    qInfo().noquote() << QStringLiteral("Listening on port %1").arg(server.port());

    const QStringList ips = localIpv4Addresses();
    if (ips.isEmpty()) {
        qInfo().noquote() << "Local IPv4: (none)";
    } else {
        for (const QString& ip : ips)
            qInfo().noquote() << QStringLiteral("Local IPv4: %1 (port %2)")
                                     .arg(ip)
                                     .arg(server.port());
    }
    qInfo().noquote() << "Press Ctrl+C to stop.";

    return app.exec();
}

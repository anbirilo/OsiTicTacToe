#include "ttt/protocol.h"

#include <QtEndian>
#include <QtTest>

using namespace ttt;

class TestProtocol : public QObject
{
    Q_OBJECT

private slots:
    void encodesLengthPrefix();
    void decodesSingleFrame();
    void decodesFragmentedFrames();
    void decodesSeveralFramesInOneRead();
    void rejectsOversizedFrame();
    void rejectsMalformedJson();
    void rejectsNonObjectJson();
    void resetClearsState();
    void helperMessages();
};

void TestProtocol::encodesLengthPrefix()
{
    const QJsonObject message = proto::makeMessage(QStringLiteral("hello"));
    const QByteArray frame = proto::encodeFrame(message);

    QVERIFY(frame.size() > 4);
    const quint32 declared = qFromBigEndian<quint32>(
        reinterpret_cast<const uchar*>(frame.constData()));
    QCOMPARE(int(declared), frame.size() - 4);

    const QJsonDocument document = QJsonDocument::fromJson(frame.mid(4));
    QVERIFY(document.isObject());
    QCOMPARE(document.object().value(QStringLiteral("type")).toString(),
             QStringLiteral("hello"));
}

void TestProtocol::decodesSingleFrame()
{
    QJsonObject message = proto::makeMessage(QStringLiteral("chat"));
    message.insert(QStringLiteral("text"), QStringLiteral("Привет, мир!"));

    proto::FrameParser parser;
    parser.feed(proto::encodeFrame(message));
    QVERIFY(!parser.hasError());

    const QList<QJsonObject> messages = parser.takeMessages();
    QCOMPARE(messages.size(), 1);
    QCOMPARE(messages.first().value(QStringLiteral("type")).toString(),
             QStringLiteral("chat"));
    QCOMPARE(messages.first().value(QStringLiteral("text")).toString(),
             QStringLiteral("Привет, мир!"));
    QCOMPARE(parser.bufferedBytes(), 0);
}

void TestProtocol::decodesFragmentedFrames()
{
    const QByteArray frame = proto::encodeFrame(proto::makeMessage(QStringLiteral("ping")));

    proto::FrameParser parser;
    for (int i = 0; i < frame.size(); ++i) {
        parser.feed(frame.mid(i, 1));
        if (i + 1 < frame.size())
            QVERIFY(parser.takeMessages().isEmpty());
    }

    const QList<QJsonObject> messages = parser.takeMessages();
    QCOMPARE(messages.size(), 1);
    QCOMPARE(messages.first().value(QStringLiteral("type")).toString(),
             QStringLiteral("ping"));
}

void TestProtocol::decodesSeveralFramesInOneRead()
{
    QByteArray data;
    data += proto::encodeFrame(proto::makeMessage(QStringLiteral("one")));
    data += proto::encodeFrame(proto::makeMessage(QStringLiteral("two")));
    data += proto::encodeFrame(proto::makeMessage(QStringLiteral("three")));

    proto::FrameParser parser;
    parser.feed(data);
    const QList<QJsonObject> messages = parser.takeMessages();
    QCOMPARE(messages.size(), 3);
    QCOMPARE(messages.at(0).value(QStringLiteral("type")).toString(), QStringLiteral("one"));
    QCOMPARE(messages.at(1).value(QStringLiteral("type")).toString(), QStringLiteral("two"));
    QCOMPARE(messages.at(2).value(QStringLiteral("type")).toString(), QStringLiteral("three"));
}

void TestProtocol::rejectsOversizedFrame()
{
    QByteArray header(4, Qt::Uninitialized);
    qToBigEndian<quint32>(proto::kMaxFrameSize + 1,
                          reinterpret_cast<uchar*>(header.data()));

    proto::FrameParser parser;
    parser.feed(header);
    QVERIFY(parser.hasError());
    QVERIFY(parser.takeMessages().isEmpty());
}

void TestProtocol::rejectsMalformedJson()
{
    const QByteArray payload = QByteArrayLiteral("{not json");
    QByteArray frame(4, Qt::Uninitialized);
    qToBigEndian<quint32>(static_cast<quint32>(payload.size()),
                          reinterpret_cast<uchar*>(frame.data()));
    frame += payload;

    proto::FrameParser parser;
    parser.feed(frame);
    QVERIFY(parser.hasError());
    QVERIFY(parser.takeMessages().isEmpty());
}

void TestProtocol::rejectsNonObjectJson()
{
    const QByteArray payload = QByteArrayLiteral("[]");
    QByteArray frame(4, Qt::Uninitialized);
    qToBigEndian<quint32>(static_cast<quint32>(payload.size()),
                          reinterpret_cast<uchar*>(frame.data()));
    frame += payload;

    proto::FrameParser parser;
    parser.feed(frame);
    QVERIFY(parser.hasError());
}

void TestProtocol::resetClearsState()
{
    QByteArray header(4, Qt::Uninitialized);
    qToBigEndian<quint32>(proto::kMaxFrameSize + 1,
                          reinterpret_cast<uchar*>(header.data()));

    proto::FrameParser parser;
    parser.feed(header);
    QVERIFY(parser.hasError());

    parser.reset();
    QVERIFY(!parser.hasError());
    parser.feed(proto::encodeFrame(proto::makeMessage(QStringLiteral("ok"))));
    QCOMPARE(parser.takeMessages().size(), 1);
}

void TestProtocol::helperMessages()
{
    const QJsonObject error = proto::makeError(QStringLiteral("room_full"),
                                               QStringLiteral("Комната занята"));
    QCOMPARE(error.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
    QCOMPARE(error.value(QStringLiteral("code")).toString(), QStringLiteral("room_full"));
    QCOMPARE(error.value(QStringLiteral("message")).toString(),
             QStringLiteral("Комната занята"));

    const QJsonObject message = proto::makeMessage(QStringLiteral("hello"));
    QCOMPARE(message.size(), 1);
    QCOMPARE(message.value(QStringLiteral("type")).toString(), QStringLiteral("hello"));
}

QTEST_GUILESS_MAIN(TestProtocol)
#include "test_protocol.moc"

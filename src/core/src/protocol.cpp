#include "ttt/protocol.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QtEndian>

namespace ttt::proto {

QByteArray encodeFrame(const QJsonObject& message)
{
    const QByteArray payload = QJsonDocument(message).toJson(QJsonDocument::Compact);
    if (payload.isEmpty() || static_cast<quint32>(payload.size()) > kMaxFrameSize)
        return QByteArray();

    QByteArray frame(4, Qt::Uninitialized);
    qToBigEndian<quint32>(static_cast<quint32>(payload.size()),
                          reinterpret_cast<uchar*>(frame.data()));
    frame.append(payload);
    return frame;
}

QJsonObject makeMessage(const QString& type)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), type);
    return object;
}

QJsonObject makeError(const QString& code, const QString& message)
{
    QJsonObject object = makeMessage(QStringLiteral("error"));
    object.insert(QStringLiteral("code"), code);
    object.insert(QStringLiteral("message"), message);
    return object;
}

void FrameParser::feed(const QByteArray& data)
{
    if (hasError() || data.isEmpty())
        return;

    m_buffer.append(data);

    while (m_buffer.size() >= 4) {
        const quint32 length = qFromBigEndian<quint32>(
            reinterpret_cast<const uchar*>(m_buffer.constData()));
        if (length == 0 || length > kMaxFrameSize) {
            m_error = QStringLiteral("Недопустимый размер кадра: %1 байт").arg(length);
            m_buffer.clear();
            m_pending.clear();
            return;
        }
        if (static_cast<quint32>(m_buffer.size()) < 4 + length)
            break; // wait for the rest of the frame

        const QByteArray payload = m_buffer.mid(4, static_cast<int>(length));
        m_buffer.remove(0, 4 + static_cast<int>(length));

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            m_error = QStringLiteral("Некорректный JSON: %1").arg(parseError.errorString());
            m_buffer.clear();
            m_pending.clear();
            return;
        }
        m_pending.append(document.object());
    }
}

QList<QJsonObject> FrameParser::takeMessages()
{
    const QList<QJsonObject> messages = m_pending;
    m_pending.clear();
    return messages;
}

void FrameParser::reset()
{
    m_buffer.clear();
    m_pending.clear();
    m_error.clear();
}

} // namespace ttt::proto

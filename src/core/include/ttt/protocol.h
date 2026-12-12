#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace ttt::proto {

/// Maximum size of a single JSON payload (64 KiB). Protects the server from
/// malicious clients that try to allocate huge buffers.
inline constexpr quint32 kMaxFrameSize = 64u * 1024u;

/// Serialises \p message to compact JSON and prefixes it with a 4-byte
/// big-endian payload length.
QByteArray encodeFrame(const QJsonObject& message);

/// Convenience helper: {"type": ...}.
QJsonObject makeMessage(const QString& type);
QJsonObject makeError(const QString& code, const QString& message);

/// Incremental decoder for the length-prefixed framing used by the game.
/// Handles fragmented TCP reads, several frames in one read and protocol
/// violations (oversized or malformed frames).
class FrameParser
{
public:
    void feed(const QByteArray& data);

    /// Returns all completely received messages and removes them from the
    /// internal buffer. Returns an empty list after a protocol error.
    QList<QJsonObject> takeMessages();

    bool hasError() const { return !m_error.isEmpty(); }
    QString errorString() const { return m_error; }
    qsizetype bufferedBytes() const { return m_buffer.size(); }
    void reset();

private:
    QByteArray m_buffer;
    QList<QJsonObject> m_pending;
    QString m_error;
};

} // namespace ttt::proto

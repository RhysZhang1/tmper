#include "ipc_client.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

#ifndef TMPER_VERSION
#define TMPER_VERSION "1.0.0"
#endif

namespace {

QString nonEmptyEnv(const char *name) {
    const QByteArray val = qgetenv(name);
    return val.isEmpty() ? QString() : QString::fromUtf8(val);
}

bool isExecutableFile(const QString &path) {
    if (path.isEmpty()) {
        return false;
    }
    const QFileInfo info(path);
    return info.exists() && info.isFile() && info.isExecutable();
}

} // namespace

IpcClient::IpcClient(QObject *parent) : QObject(parent) {
    connect(&m_socket, &QLocalSocket::connected, this, &IpcClient::onSocketConnected);
    connect(&m_socket, &QLocalSocket::disconnected, this, &IpcClient::onSocketDisconnected);
    connect(&m_socket, &QLocalSocket::readyRead, this, &IpcClient::onSocketReadyRead);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, &IpcClient::onSocketError);

    m_reconnectTimer.setInterval(200);
    connect(&m_reconnectTimer, &QTimer::timeout, this, &IpcClient::onReconnectTick);
}

IpcClient::~IpcClient() {
    disconnectCleanly();
}

void IpcClient::setDaemonBinaryHint(const QString &path) {
    m_daemonBinHint = path;
}

QString IpcClient::resolveSocketPath() {
    const QString runtimeOverride = nonEmptyEnv("TMPER_RUNTIME_DIR");
    if (!runtimeOverride.isEmpty()) {
        return QDir(runtimeOverride).filePath(QStringLiteral("socket"));
    }
    const QString xdgRuntime = nonEmptyEnv("XDG_RUNTIME_DIR");
    if (!xdgRuntime.isEmpty()) {
        return QDir(xdgRuntime).filePath(QStringLiteral("tmper/socket"));
    }
    const QString stateOverride = nonEmptyEnv("TMPER_STATE_DIR");
    if (!stateOverride.isEmpty()) {
        return QDir(stateOverride).filePath(QStringLiteral("run/socket"));
    }
    const QString xdgState = nonEmptyEnv("XDG_STATE_HOME");
    if (!xdgState.isEmpty()) {
        return QDir(xdgState).filePath(QStringLiteral("tmper/run/socket"));
    }
    return QDir::home().filePath(QStringLiteral(".local/state/tmper/run/socket"));
}

QString IpcClient::resolveDaemonBinary(const QString &hint) {
    if (isExecutableFile(hint)) {
        return hint;
    }
    const QString envBin = nonEmptyEnv("TMPER_BIN");
    if (isExecutableFile(envBin)) {
        return envBin;
    }
    const QString appDir = QCoreApplication::applicationDirPath();
    if (!appDir.isEmpty()) {
        const QString sibling = QDir(appDir).filePath(QStringLiteral("tmper"));
        if (isExecutableFile(sibling)) {
            return sibling;
        }
        QDir dir(appDir);
        for (int i = 0; i < 5; ++i) {
            for (const QString &rel :
                 {QStringLiteral("target/release/tmper"), QStringLiteral("target/debug/tmper")}) {
                const QString cand = dir.filePath(rel);
                if (isExecutableFile(cand)) {
                    return cand;
                }
            }
            if (!dir.cdUp()) {
                break;
            }
        }
    }
    const QString inPath = QStandardPaths::findExecutable(QStringLiteral("tmper"));
    if (isExecutableFile(inPath)) {
        return inPath;
    }
    return QStringLiteral("tmper");
}

QByteArray IpcClient::encodeFrame(const QJsonObject &obj, QString *errorOut) {
    const QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxMessageBytes) {
        if (errorOut) {
            *errorOut = QStringLiteral("message exceeds 64 MiB protocol cap");
        }
        return {};
    }
    if (bytes.size() <= kMaxLineBytes) {
        QByteArray out = bytes;
        out.append('\n');
        return out;
    }

    QByteArray out;
    for (qsizetype offset = 0; offset < bytes.size(); offset += kChunkBytes) {
        const qsizetype len = qMin(kChunkBytes, bytes.size() - offset);
        const bool more = (offset + len) < bytes.size();
        QJsonObject chunk;
        chunk.insert(QStringLiteral("_tmper_chunk"), QString::fromLatin1(bytes.mid(offset, len).toBase64()));
        chunk.insert(QStringLiteral("more"), more);
        out.append(QJsonDocument(chunk).toJson(QJsonDocument::Compact));
        out.append('\n');
    }
    return out;
}

void IpcClient::resetFramingState() {
    m_readBuffer.clear();
    m_chunkAssembled.clear();
    m_chunkCount = 0;
}

IpcClient::FeedResult IpcClient::feedBytes(const QByteArray &data) {
    FeedResult result;
    m_readBuffer.append(data);

    while (true) {
        const qsizetype nl = m_readBuffer.indexOf('\n');
        if (nl < 0) {
            if (m_readBuffer.size() > kMaxLineBytes) {
                result.error = QStringLiteral("incoming IPC line exceeds 1 MiB cap");
                resetFramingState();
            }
            break;
        }

        if (nl > kMaxLineBytes) {
            result.error = QStringLiteral("incoming IPC line exceeds 1 MiB cap");
            resetFramingState();
            break;
        }

        QByteArray line = m_readBuffer.left(nl);
        m_readBuffer.remove(0, nl + 1);
        if (line.endsWith('\r')) {
            line.chop(1);
        }
        if (line.isEmpty()) {
            continue;
        }

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            result.error = QStringLiteral("malformed JSON frame: %1").arg(parseError.errorString());
            resetFramingState();
            break;
        }

        const QJsonObject obj = doc.object();
        if (obj.contains(QStringLiteral("_tmper_chunk"))) {
            ++m_chunkCount;
            if (m_chunkCount > kMaxChunks) {
                result.error = QStringLiteral("chunk sequence exceeds limit");
                resetFramingState();
                break;
            }
            const QByteArray raw =
                QByteArray::fromBase64(obj.value(QStringLiteral("_tmper_chunk")).toString().toLatin1());
            if (raw.isEmpty()) {
                result.error = QStringLiteral("empty IPC chunk");
                resetFramingState();
                break;
            }
            if (m_chunkAssembled.size() + raw.size() > kMaxMessageBytes) {
                result.error = QStringLiteral("reassembled IPC message exceeds 64 MiB cap");
                resetFramingState();
                break;
            }
            m_chunkAssembled.append(raw);
            if (!obj.value(QStringLiteral("more")).toBool(false)) {
                QJsonParseError fullErr;
                const QJsonDocument fullDoc = QJsonDocument::fromJson(m_chunkAssembled, &fullErr);
                m_chunkAssembled.clear();
                m_chunkCount = 0;
                if (fullErr.error != QJsonParseError::NoError || !fullDoc.isObject()) {
                    result.error = QStringLiteral("malformed chunked JSON message: %1")
                                       .arg(fullErr.errorString());
                    resetFramingState();
                    break;
                }
                result.events.push_back(fullDoc.object());
            }
        } else {
            if (m_chunkCount > 0) {
                result.error = QStringLiteral("message interrupted chunk sequence");
                resetFramingState();
                break;
            }
            result.events.push_back(obj);
        }
    }

    return result;
}

void IpcClient::start() {
    m_shuttingDown = false;
    m_spawnedThisOutage = false;
    m_outageStartMs = QDateTime::currentMSecsSinceEpoch();
    attemptConnect();
}

void IpcClient::disconnectCleanly() {
    if (m_shuttingDown) {
        return;
    }
    m_shuttingDown = true;
    m_reconnectTimer.stop();

    if (m_connected && m_socket.state() == QLocalSocket::ConnectedState) {
        QJsonObject unsub;
        unsub.insert(QStringLiteral("t"), QStringLiteral("subscribe_visualizer"));
        unsub.insert(QStringLiteral("on"), false);
        writeRawRequest(unsub);
        m_socket.flush();
        m_socket.waitForBytesWritten(80);
    }

    if (m_socket.state() != QLocalSocket::UnconnectedState) {
        m_socket.disconnectFromServer();
        if (m_socket.state() != QLocalSocket::UnconnectedState) {
            m_socket.abort();
        }
    }
    m_connected = false;
    m_handshaking = false;
    resetFramingState();
}

void IpcClient::sendRequest(const QJsonObject &request) {
    if (m_connected && m_socket.state() == QLocalSocket::ConnectedState) {
        writeRawRequest(request);
        return;
    }
    if (m_outbox.size() >= kOutboxLimit) {
        m_outbox.dequeue();
    }
    m_outbox.enqueue(request);
}

void IpcClient::writeRawRequest(const QJsonObject &request) {
    QString err;
    const QByteArray payload = encodeFrame(request, &err);
    if (payload.isEmpty()) {
        return;
    }
    m_socket.write(payload);
    m_socket.flush();
}

void IpcClient::flushOutbox() {
    while (!m_outbox.isEmpty() && m_connected && m_socket.state() == QLocalSocket::ConnectedState) {
        writeRawRequest(m_outbox.dequeue());
    }
}

void IpcClient::attemptConnect() {
    if (m_shuttingDown) {
        return;
    }
    if (m_socket.state() == QLocalSocket::ConnectedState ||
        m_socket.state() == QLocalSocket::ConnectingState) {
        return;
    }

    resetFramingState();
    m_handshaking = false;
    const QString sockPath = resolveSocketPath();
    m_socket.connectToServer(sockPath);
}

void IpcClient::spawnDaemonIfNeeded() {
    if (m_spawnedThisOutage || m_shuttingDown) {
        return;
    }
    m_spawnedThisOutage = true;

    const QString bin = resolveDaemonBinary(m_daemonBinHint);
    qint64 pid = 0;
    const bool ok = QProcess::startDetached(bin, {QStringLiteral("daemon")}, QString(), &pid);
    if (!ok) {
        setDisconnectedState(
            QStringLiteral("Cannot start background player (%1)").arg(bin));
    }
}

void IpcClient::setDisconnectedState(const QString &reason) {
    const bool wasConnected = m_connected;
    m_connected = false;
    m_handshaking = false;
    m_connectionReason = reason;
    if (wasConnected || !reason.isEmpty()) {
        emit connectedChanged(false, reason);
    }
}

void IpcClient::onSocketConnected() {
    if (m_shuttingDown) {
        return;
    }
    m_handshaking = true;
    QJsonObject hello;
    hello.insert(QStringLiteral("t"), QStringLiteral("hello"));
    hello.insert(QStringLiteral("proto"), kProtocolVersion);
    hello.insert(QStringLiteral("version"), QStringLiteral(TMPER_VERSION));
    writeRawRequest(hello);
}

void IpcClient::onSocketDisconnected() {
    if (m_shuttingDown) {
        return;
    }
    resetFramingState();
    setDisconnectedState(QStringLiteral("Background player disconnected — reconnecting…"));
    m_spawnedThisOutage = false;
    m_outageStartMs = QDateTime::currentMSecsSinceEpoch();
    if (!m_reconnectTimer.isActive()) {
        m_reconnectTimer.start();
    }
}

void IpcClient::onSocketError(QLocalSocket::LocalSocketError) {
    if (m_shuttingDown) {
        return;
    }
    const QString errStr = m_socket.errorString();
    if (m_socket.state() != QLocalSocket::UnconnectedState) {
        m_socket.abort();
    }

    if (!m_spawnedThisOutage) {
        spawnDaemonIfNeeded();
    }
    setDisconnectedState(QStringLiteral("Connecting to background player… (%1)").arg(errStr));

    if (!m_reconnectTimer.isActive()) {
        m_reconnectTimer.start();
    }
}

void IpcClient::onReconnectTick() {
    if (m_shuttingDown) {
        m_reconnectTimer.stop();
        return;
    }
    if (m_connected) {
        m_reconnectTimer.stop();
        return;
    }
    if (!m_spawnedThisOutage) {
        spawnDaemonIfNeeded();
    }
    attemptConnect();
}

void IpcClient::onSocketReadyRead() {
    const QByteArray incoming = m_socket.readAll();
    const FeedResult res = feedBytes(incoming);
    if (!res.error.isEmpty()) {
        m_socket.abort();
        return;
    }

    for (const QJsonObject &event : res.events) {
        const QString tag = event.value(QStringLiteral("t")).toString();
        if (m_handshaking && tag == QStringLiteral("welcome")) {
            const int proto = event.value(QStringLiteral("proto")).toInt(-1);
            if (proto != kProtocolVersion) {
                setDisconnectedState(
                    QStringLiteral("Daemon protocol %1 incompatible (expected %2)")
                        .arg(proto)
                        .arg(kProtocolVersion));
                m_socket.abort();
                return;
            }
            m_handshaking = false;
            m_connected = true;
            m_spawnedThisOutage = false;
            m_connectionReason.clear();
            m_daemonPid = static_cast<quint32>(event.value(QStringLiteral("pid")).toInt(0));
            m_reconnectTimer.stop();
            emit connectedChanged(true, QString());
            emit handshakeComplete(m_daemonPid);
            flushOutbox();
            continue;
        }
        emit eventReceived(event);
    }
}

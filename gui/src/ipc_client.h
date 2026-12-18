#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QTimer>
#include <QVector>

class IpcClient : public QObject {
    Q_OBJECT

public:
    static constexpr int kProtocolVersion = 2;
    static constexpr qsizetype kMaxLineBytes = 1024 * 1024;
    static constexpr qsizetype kMaxMessageBytes = 64 * 1024 * 1024;
    static constexpr qsizetype kChunkBytes = 512 * 1024;
    static constexpr int kMaxChunks = 1024;
    static constexpr int kOutboxLimit = 256;

    struct FeedResult {
        QVector<QJsonObject> events;
        QString error;
    };

    explicit IpcClient(QObject *parent = nullptr);
    ~IpcClient() override;

    void setDaemonBinaryHint(const QString &path);
    void start();
    void disconnectCleanly();
    void sendRequest(const QJsonObject &request);

    bool isConnected() const { return m_connected; }
    QString connectionReason() const { return m_connectionReason; }
    quint32 daemonPid() const { return m_daemonPid; }

    static QString resolveSocketPath();
    static QString resolveDaemonBinary(const QString &hint = QString());
    static QByteArray encodeFrame(const QJsonObject &obj, QString *errorOut = nullptr);
    FeedResult feedBytes(const QByteArray &data);
    void resetFramingState();

signals:
    void connectedChanged(bool connected, const QString &reason);
    void handshakeComplete(quint32 pid);
    void eventReceived(const QJsonObject &event);

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketReadyRead();
    void onSocketError(QLocalSocket::LocalSocketError error);
    void onReconnectTick();

private:
    void attemptConnect();
    void spawnDaemonIfNeeded();
    void writeRawRequest(const QJsonObject &request);
    void flushOutbox();
    void setDisconnectedState(const QString &reason);

    QLocalSocket m_socket;
    QTimer m_reconnectTimer;
    QString m_daemonBinHint;
    QByteArray m_readBuffer;
    QByteArray m_chunkAssembled;
    int m_chunkCount = 0;

    QQueue<QJsonObject> m_outbox;
    bool m_connected = false;
    bool m_handshaking = false;
    bool m_shuttingDown = false;
    bool m_spawnedThisOutage = false;
    QString m_connectionReason;
    quint32 m_daemonPid = 0;
    qint64 m_outageStartMs = 0;
};

#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>

class MirrorEndpoint final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool serverMode READ serverMode CONSTANT)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool connected READ connected NOTIFY changed)

public:
    explicit MirrorEndpoint(bool serverMode, QObject* parent = nullptr);

    bool serverMode() const { return serverMode_; }
    QString status() const;
    QString error() const { return error_; }
    QString message() const { return message_; }
    bool active() const;
    bool connected() const;

    Q_INVOKABLE bool start(int port);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool send(const QString& message);

signals:
    void changed();

private:
    void acceptConnection();
    void attach(QTcpSocket* socket);
    void receive(QTcpSocket* socket);
    void failPeer(QTcpSocket* socket, const QString& reason);
    void setError(const QString& reason);

    static constexpr qsizetype maxMessageSize = 4096;
    static constexpr qsizetype headerSize = 4;
    static constexpr qint64 maxQueuedOutput = 64 * 1024;
    const bool serverMode_;
    QTcpServer server_;
    QTcpSocket* peer_ = nullptr;
    QByteArray bytes_;
    QString message_;
    QString error_;
};

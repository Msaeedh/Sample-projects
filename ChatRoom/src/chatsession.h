#pragma once

#include <QObject>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QVariantList>

class ChatSession final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString detail READ detail NOTIFY stateChanged)
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)

public:
    explicit ChatSession(QObject *parent = nullptr);
    QString state() const { return state_; }
    QString detail() const { return detail_; }
    QVariantList messages() const { return messages_; }
    Q_INVOKABLE void host(int port, bool allowLan = false);
    Q_INVOKABLE void join(int port, const QString &address = QStringLiteral("127.0.0.1"));
    Q_INVOKABLE void disconnectSession();
    Q_INVOKABLE bool send(const QString &message);

signals:
    void stateChanged();
    void messagesChanged();

private:
    void setState(const QString &state, const QString &detail);
    void reset();
    void attach(QTcpSocket *socket);
    void receive();
    void addMessage(const QString &text, bool outgoing);
    void fail(const QString &reason);

    QTcpServer server_;
    QPointer<QTcpSocket> socket_;
    QTimer connectTimer_;
    QByteArray pending_;
    QVariantList messages_;
    QString state_ = QStringLiteral("idle");
    QString detail_ = QStringLiteral("Host or join a chat on this computer.");
};

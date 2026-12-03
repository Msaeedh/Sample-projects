#include "chatsession.h"

#include <QDateTime>
#include <QStringDecoder>

namespace {
constexpr int frameLimit = 4096;
constexpr int historyLimit = 200;
constexpr int joinTimeoutMs = 5000;
bool validPort(int port) { return port > 0 && port <= 65535; }
bool hasControls(const QString &text) {
    for (const QChar ch : text) {
        if (ch.category() == QChar::Other_Control || ch.category() == QChar::Other_Format
            || ch.category() == QChar::Separator_Line || ch.category() == QChar::Separator_Paragraph)
            return true;
    }
    return false;
}
}

ChatSession::ChatSession(QObject *parent) : QObject(parent) {
    connectTimer_.setSingleShot(true);
    connect(&connectTimer_, &QTimer::timeout, this, [this] {
        fail(tr("Connection timed out. Is the other window hosting?"));
    });
    connect(&server_, &QTcpServer::newConnection, this, [this] {
        auto *peer = server_.nextPendingConnection();
        if (!peer) return;
        server_.close();
        while (server_.hasPendingConnections())
            server_.nextPendingConnection()->deleteLater();
        attach(peer);
        setState("connected", tr("Connected to %1.").arg(socket_->peerAddress().toString()));
    });
}

void ChatSession::setState(const QString &state, const QString &detail) {
    state_ = state;
    detail_ = detail;
    emit stateChanged();
}

void ChatSession::reset() {
    connectTimer_.stop();
    server_.close();
    while (server_.hasPendingConnections())
        server_.nextPendingConnection()->deleteLater();
    if (socket_) {
        auto *old = socket_.data();
        socket_.clear();
        old->disconnect(this);
        old->abort();
        old->deleteLater();
    }
    pending_.clear();
}

void ChatSession::fail(const QString &reason) {
    reset();
    setState("error", reason);
}

void ChatSession::disconnectSession() {
    reset();
    setState("idle", tr("Session closed. You can host or join again."));
}

void ChatSession::host(int port, bool allowLan) {
    reset();
    if (!validPort(port)) {
        fail(tr("Enter a port between 1 and 65535."));
        return;
    }
    if (!server_.listen(allowLan ? QHostAddress::AnyIPv4 : QHostAddress::LocalHost, quint16(port))) {
        fail(tr("Could not host on port %1: %2").arg(port).arg(server_.errorString()));
        return;
    }
    messages_.clear();
    emit messagesChanged();
    setState("waiting", allowLan ? tr("Waiting for a peer on LAN port %1.").arg(port)
                                 : tr("Waiting on 127.0.0.1:%1.").arg(port));
}

void ChatSession::join(int port, const QString &address) {
    reset();
    if (!validPort(port)) {
        fail(tr("Enter a port between 1 and 65535."));
        return;
    }
    QHostAddress target;
    if (!target.setAddress(address.trimmed()) || target.protocol() != QAbstractSocket::IPv4Protocol
        || target == QHostAddress::AnyIPv4 || target == QHostAddress::Broadcast || target.isMulticast()) {
        fail(tr("Enter a valid peer IPv4 address, such as 127.0.0.1."));
        return;
    }
    messages_.clear();
    emit messagesChanged();
    auto *peer = new QTcpSocket(this);
    attach(peer);
    setState("connecting", tr("Connecting to %1:%2…").arg(target.toString()).arg(port));
    connectTimer_.start(joinTimeoutMs);
    peer->connectToHost(target, quint16(port));
}

void ChatSession::attach(QTcpSocket *peer) {
    socket_ = peer;
    peer->setParent(this);
    peer->setReadBufferSize(frameLimit * 2);
    connect(peer, &QTcpSocket::connected, this, [this] {
        connectTimer_.stop();
        setState("connected", tr("Connected to %1.").arg(socket_->peerAddress().toString()));
    });
    connect(peer, &QTcpSocket::readyRead, this, &ChatSession::receive);
    connect(peer, &QTcpSocket::disconnected, this, [this] {
        reset();
        setState("idle", tr("The peer disconnected."));
    });
    connect(peer, &QTcpSocket::errorOccurred, this, [this, peer](QAbstractSocket::SocketError error) {
        if (error == QAbstractSocket::RemoteHostClosedError) return;
        fail(tr("Connection error: %1").arg(peer->errorString()));
    });
}

void ChatSession::receive() {
    if (!socket_) return;
    while (socket_ && socket_->bytesAvailable() > 0) {
        pending_.append(socket_->read(frameLimit));
        qsizetype end = -1;
        while ((end = pending_.indexOf('\n')) >= 0) {
            if (end > frameLimit) {
                fail(tr("Disconnected: the peer sent an oversized message."));
                return;
            }
            const auto payload = pending_.left(end);
            pending_.remove(0, end + 1);
            QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
            const QString message = decoder(payload);
            if (decoder.hasError() || message.trimmed().isEmpty() || hasControls(message)) {
                fail(tr("Disconnected: the peer sent an invalid message."));
                return;
            }
            addMessage(message, false);
        }
        if (pending_.size() > frameLimit) {
            fail(tr("Disconnected: the peer sent an oversized message."));
            return;
        }
    }
}

bool ChatSession::send(const QString &message) {
    const auto text = message.trimmed();
    const auto payload = text.toUtf8();
    if (state_ != "connected" || !socket_ || text.isEmpty() || payload.size() > frameLimit || hasControls(text))
        return false;
    if (socket_->bytesToWrite() + payload.size() + 1 > frameLimit * 8) return false;
    if (socket_->write(payload + '\n') != payload.size() + 1) return false;
    addMessage(text, true);
    return true;
}

void ChatSession::addMessage(const QString &text, bool outgoing) {
    if (messages_.size() == historyLimit) messages_.removeFirst();
    messages_.append(QVariantMap{{"text", text}, {"outgoing", outgoing},
                                 {"time", QDateTime::currentDateTime().toString("HH:mm")}});
    emit messagesChanged();
}

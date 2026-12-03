#include "endpoint.h"

#include <QHostAddress>
#include <QStringDecoder>
#include <QtEndian>

MirrorEndpoint::MirrorEndpoint(bool serverMode, QObject* parent)
    : QObject(parent), serverMode_(serverMode)
{
    server_.setMaxPendingConnections(4);
    connect(&server_, &QTcpServer::newConnection, this, &MirrorEndpoint::acceptConnection);
}

bool MirrorEndpoint::active() const
{
    return serverMode_ ? server_.isListening()
                       : peer_ && peer_->state() != QAbstractSocket::UnconnectedState;
}

bool MirrorEndpoint::connected() const
{
    return peer_ && peer_->state() == QAbstractSocket::ConnectedState;
}

QString MirrorEndpoint::status() const
{
    if (connected())
        return tr("Connected");
    if (active())
        return serverMode_ ? tr("Listening") : tr("Connecting");
    return tr("Offline");
}

bool MirrorEndpoint::start(int port)
{
    if (active() || port < 1 || port > 65535) {
        setError(tr("Enter a port between 1 and 65535 while offline."));
        return false;
    }

    error_.clear();
    message_.clear();
    bytes_.clear();
    if (serverMode_) {
        if (!server_.listen(QHostAddress::LocalHost, quint16(port))) {
            setError(server_.errorString());
            return false;
        }
    } else {
        auto* socket = new QTcpSocket(this);
        attach(socket);
        socket->connectToHost(QHostAddress::LocalHost, quint16(port));
    }
    emit changed();
    return true;
}

void MirrorEndpoint::stop()
{
    server_.close();
    if (auto* socket = peer_) {
        peer_ = nullptr;
        socket->abort();
        socket->deleteLater();
    }
    bytes_.clear();
    error_.clear();
    emit changed();
}

bool MirrorEndpoint::send(const QString& message)
{
    if (serverMode_ || !connected()) {
        setError(tr("Connect to the server first."));
        return false;
    }
    if (message.isEmpty() || message.size() > maxMessageSize) {
        setError(tr("Send 1 to 4,096 UTF-8 bytes."));
        return false;
    }
    const QByteArray payload = message.toUtf8();
    if (payload.size() > maxMessageSize) {
        setError(tr("Send 1 to 4,096 UTF-8 bytes."));
        return false;
    }
    if (peer_->bytesToWrite() + headerSize + payload.size() > maxQueuedOutput) {
        setError(tr("The send queue is busy. Try again shortly."));
        return false;
    }

    QByteArray frame(headerSize, '\0');
    qToBigEndian(quint32(payload.size()), frame.data());
    frame.append(payload);
    if (peer_->write(frame) != frame.size()) {
        setError(tr("Could not queue the message."));
        return false;
    }
    error_.clear();
    message_ = message;
    emit changed();
    return true;
}

void MirrorEndpoint::acceptConnection()
{
    while (server_.hasPendingConnections()) {
        auto* socket = server_.nextPendingConnection();
        if (peer_) {
            socket->abort();
            socket->deleteLater();
            continue;
        }
        error_.clear();
        bytes_.clear();
        attach(socket);
        emit changed();
        receive(socket);
    }
}

void MirrorEndpoint::attach(QTcpSocket* socket)
{
    socket->setReadBufferSize(2 * (maxMessageSize + headerSize));
    peer_ = socket;
    connect(socket, &QTcpSocket::connected, this, &MirrorEndpoint::changed);
    connect(socket, &QTcpSocket::readyRead, this, [this, socket] { receive(socket); });
    connect(socket, &QTcpSocket::stateChanged, this, [this, socket](auto state) {
        if (peer_ != socket)
            return;
        if (state == QAbstractSocket::UnconnectedState) {
            peer_ = nullptr;
            bytes_.clear();
            socket->deleteLater();
        }
        emit changed();
    });
    connect(socket, &QTcpSocket::errorOccurred, this, [this, socket](auto error) {
        if (peer_ == socket && error != QAbstractSocket::RemoteHostClosedError)
            setError(socket->errorString());
    });
}

void MirrorEndpoint::receive(QTcpSocket* socket)
{
    if (socket != peer_)
        return;
    if (!serverMode_ && socket->bytesAvailable() > 0) {
        failPeer(socket, tr("The client does not accept incoming frames."));
        return;
    }

    bool updated = false;
    while (socket->bytesAvailable() > 0 && socket == peer_) {
        const qsizetype target = bytes_.size() < headerSize
            ? headerSize
            : headerSize + qFromBigEndian<quint32>(bytes_.constData());
        const qsizetype wanted = target - bytes_.size();
        const QByteArray chunk = socket->read(wanted);
        if (chunk.isEmpty())
            break;
        bytes_.append(chunk);
        if (bytes_.size() < headerSize)
            continue;
        const quint32 length = qFromBigEndian<quint32>(bytes_.constData());
        if (length == 0 || length > maxMessageSize) {
            failPeer(socket, tr("Closed a connection with an invalid frame length."));
            return;
        }
        if (bytes_.size() != headerSize + qsizetype(length))
            continue;

        QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
        const QString decoded = decoder.decode(QByteArrayView(bytes_).sliced(headerSize));
        if (decoder.hasError()) {
            failPeer(socket, tr("Closed a connection with invalid UTF-8."));
            return;
        }
        message_ = decoded;
        bytes_.clear();
        updated = true;
    }
    if (updated)
        emit changed();
}

void MirrorEndpoint::failPeer(QTcpSocket* socket, const QString& reason)
{
    setError(reason);
    if (socket == peer_)
        socket->abort();
}

void MirrorEndpoint::setError(const QString& reason)
{
    error_ = reason;
    emit changed();
}

#include "endpoint.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QThread>
#include <QtEndian>

#include <functional>
#include <iostream>

namespace {
bool await(const std::function<bool()>& predicate, int milliseconds = 3000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < milliseconds) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(1);
    }
    return predicate();
}

QByteArray frame(const QByteArray& payload)
{
    QByteArray wire(4, '\0');
    qToBigEndian(quint32(payload.size()), wire.data());
    return wire + payload;
}
}

#define CHECK(condition) do { \
    if (!(condition)) { \
        std::cerr << "Failed at " << __LINE__ << ": " #condition << '\n'; \
        return 1; \
    } \
} while (false)

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTcpServer reserve;
    CHECK(reserve.listen(QHostAddress::LocalHost, 0));
    const auto port = reserve.serverPort();
    reserve.close();

    MirrorEndpoint server(true);
    MirrorEndpoint client(false);

    CHECK(!server.start(0));
    CHECK(!client.send(QStringLiteral("not connected")));
    CHECK(server.start(port));
    CHECK(server.active());
    CHECK(client.start(port));
    CHECK(await([&] { return server.connected() && client.connected(); }));
    CHECK(!client.send(QString()));
    CHECK(!client.send(QString(4097, u'x')));
    CHECK(!client.send(QString(2049, u'é')));
    const QString expression = QStringLiteral("(48 + 12) / 5");
    CHECK(client.send(expression));
    CHECK(await([&] { return server.message() == expression; }));
    CHECK(client.send(QStringLiteral("déjà vu")));
    CHECK(await([&] { return server.message() == QStringLiteral("déjà vu"); }));
    CHECK(client.send(QString(4096, u'x')));
    CHECK(await([&] { return server.message().size() == 4096; }));
    client.stop();
    CHECK(await([&] { return !server.connected(); }));
    CHECK(server.active());

    QTcpSocket raw;
    raw.connectToHost(QHostAddress::LocalHost, port);
    CHECK(await([&] { return server.connected(); }));

    QTcpSocket extra;
    bool extraConnected = false;
    bool extraDisconnected = false;
    QObject::connect(&extra, &QTcpSocket::connected, [&] { extraConnected = true; });
    QObject::connect(&extra, &QTcpSocket::disconnected, [&] { extraDisconnected = true; });
    extra.connectToHost(QHostAddress::LocalHost, port);
    CHECK(await([&] { return extraConnected && extraDisconnected; }));
    CHECK(raw.state() == QAbstractSocket::ConnectedState);

    const QByteArray split = frame("split frame");
    CHECK(raw.write(split.left(2)) == 2);
    CHECK(await([&] { return raw.bytesToWrite() == 0; }));
    CHECK(raw.write(split.mid(2, 4)) == 4);
    CHECK(await([&] { return raw.bytesToWrite() == 0; }));
    CHECK(server.message().size() == 4096);
    CHECK(raw.write(split.mid(6)) == split.size() - 6);
    CHECK(await([&] { return server.message() == QStringLiteral("split frame"); }));

    const QByteArray batch = frame("first") + frame("second");
    CHECK(raw.write(batch) == batch.size());
    CHECK(await([&] { return server.message() == QStringLiteral("second"); }));

    const auto oversized = QByteArray::fromHex("00001001");
    CHECK(raw.write(oversized) == oversized.size());
    CHECK(await([&] { return !server.connected() && raw.state() == QAbstractSocket::UnconnectedState; }));
    CHECK(server.active());
    CHECK(!server.error().isEmpty());

    raw.connectToHost(QHostAddress::LocalHost, port);
    CHECK(await([&] { return server.connected() && raw.state() == QAbstractSocket::ConnectedState; }));
    const auto invalid = frame(QByteArray::fromHex("c3"));
    CHECK(raw.write(invalid) == invalid.size());
    CHECK(await([&] { return !server.connected() && raw.state() == QAbstractSocket::UnconnectedState; }));
    CHECK(!server.error().isEmpty());

    CHECK(client.start(port));
    CHECK(await([&] { return server.connected() && client.connected(); }));
    CHECK(client.send(expression));
    CHECK(await([&] { return server.message() == expression; }));
    server.stop();
    CHECK(await([&] { return !client.connected() && !server.active(); }));
    return 0;
}

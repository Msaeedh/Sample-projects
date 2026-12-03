#include "chatsession.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QThread>
#include <iostream>

namespace {
template <typename Predicate> bool until(Predicate predicate, int timeoutMs = 1800) {
    QElapsedTimer clock;
    clock.start();
    while (!predicate() && clock.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 15);
        QThread::msleep(2);
    }
    return predicate();
}
quint16 availablePort() {
    QTcpServer probe;
    return probe.listen(QHostAddress::LocalHost, 0) ? probe.serverPort() : 0;
}
QString message(const ChatSession &session, int index) {
    if (index >= session.messages().size()) return {};
    return session.messages().at(index).toMap().value("text").toString();
}
#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << "Failed at line " << __LINE__ << ": " #condition << '\n'; return 1; \
} } while (false)
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    ChatSession host, client;
    const auto port = availablePort();
    CHECK(port != 0);
    host.host(port);
    CHECK(host.state() == "waiting");
    client.join(port);
    CHECK(until([&] { return host.state() == "connected" && client.state() == "connected"; }));
    CHECK(client.send("Hello, peer."));
    CHECK(until([&] { return message(host, 0) == "Hello, peer."; }));
    CHECK(host.send(QString::fromUtf8("پاسخ دریافت شد.")));
    CHECK(until([&] { return message(client, 1) == QString::fromUtf8("پاسخ دریافت شد."); }));
    CHECK(client.messages().at(0).toMap().value("outgoing").toBool());
    CHECK(!client.messages().at(1).toMap().value("outgoing").toBool());
    CHECK(!host.send("one\ntwo"));
    CHECK(!host.send(QString(4097, 'x')));

    client.disconnectSession();
    CHECK(until([&] { return host.state() == "idle"; }));
    CHECK(!host.send("offline"));

    host.host(port);
    QTcpSocket raw;
    raw.connectToHost(QHostAddress::LocalHost, port);
    CHECK(until([&] { return host.state() == "connected" && raw.state() == QAbstractSocket::ConnectedState; }));
    CHECK(raw.write("par") == 3);
    CHECK(until([&] { return raw.bytesToWrite() == 0; }));
    CHECK(host.messages().isEmpty());
    CHECK(raw.write("tial\nsecond\n") == 12);
    CHECK(until([&] { return message(host, 0) == "partial" && message(host, 1) == "second"; }));
    CHECK(raw.write(QByteArray(4097, 'x')) == 4097);
    CHECK(until([&] { return host.state() == "error" && raw.state() == QAbstractSocket::UnconnectedState; }));

    host.host(port);
    raw.connectToHost(QHostAddress::LocalHost, port);
    CHECK(until([&] { return host.state() == "connected" && raw.state() == QAbstractSocket::ConnectedState; }));
    CHECK(raw.write(QByteArray::fromHex("ff0a")) == 2);
    CHECK(until([&] { return host.state() == "error" && raw.state() == QAbstractSocket::UnconnectedState; }));

    ChatSession otherHost;
    host.host(port);
    otherHost.host(port);
    CHECK(otherHost.state() == "error" && host.state() == "waiting");
    host.disconnectSession();
    host.host(0);
    CHECK(host.state() == "error");
    client.join(port);
    CHECK(until([&] { return client.state() == "error"; }));
    client.join(port, "not-an-address");
    CHECK(client.state() == "error" && client.detail().contains("IPv4"));
    host.host(port, true);
    client.join(port, "127.0.0.1");
    CHECK(until([&] { return host.state() == "connected" && client.state() == "connected"; }));
    std::cout << "Exchange, split/coalesced framing, input bounds, disconnect, and connection errors passed\n";
    return 0;
}

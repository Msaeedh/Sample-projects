#include "chatsession.h"

#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QTcpServer>
#include <QTimer>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("ChatRoom");
    ChatSession session;
    ChatSession demoPeer;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("chatSession", &session);
    engine.load(QUrl(QStringLiteral("qrc:/chatroom/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) return 1;

    const auto args = app.arguments();
    const int captureArg = args.indexOf("--capture");
    if (captureArg < 0 && !args.contains("--smoke")) return app.exec();
    if (captureArg >= 0 && captureArg + 1 >= args.size()) return 2;
    const auto output = captureArg >= 0 ? args.at(captureArg + 1) : QString();

    // Smoke/capture uses the normal QML controls and a second real TCP session.
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window) return 1;
    auto *port = window->findChild<QObject *>("portInput");
    auto *join = window->findChild<QObject *>("joinButton");
    auto *compose = window->findChild<QObject *>("messageInput");
    auto *send = window->findChild<QObject *>("sendButton");
    if (!port || !join || !compose || !send || send->property("enabled").toBool()) return 1;

    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost, 0)) return 3;
    const auto localPort = probe.serverPort();
    probe.close();
    demoPeer.host(localPort);

    auto click = [](QObject *button) {
        return button->property("enabled").toBool() && QMetaObject::invokeMethod(button, "clicked");
    };
    QObject::connect(&session, &ChatSession::stateChanged, &app, [&] {
        if (session.state() == "error") app.exit(1);
        if (session.state() != "connected") return;
        QTimer::singleShot(50, &app, [&] {
            compose->setProperty("text", "Hi! Is the local chat working?");
            if (!click(send)) app.exit(1);
        });
    });
    QObject::connect(&demoPeer, &ChatSession::messagesChanged, &app, [&] {
        const auto messages = demoPeer.messages();
        if (messages.size() == 1) {
            if (messages.first().toMap().value("text") != "Hi! Is the local chat working?"
                || !demoPeer.send("Yes! I received your message over TCP."))
                app.exit(1);
        } else if (messages.size() == 3) {
            QTimer::singleShot(250, &app, [&] {
                const auto rendered = window->grabWindow();
                const bool valid = !rendered.isNull() && (output.isEmpty() || rendered.save(output));
                app.exit(valid ? 0 : 1);
            });
        }
    });
    QObject::connect(&session, &ChatSession::messagesChanged, &app, [&] {
        const auto messages = session.messages();
        if (messages.size() != 2) return;
        if (messages.last().toMap().value("text") != "Yes! I received your message over TCP.") {
            app.exit(1);
            return;
        }
        compose->setProperty("text", "Perfect. The connection is ready.");
        if (!click(send)) app.exit(1);
    });
    QTimer::singleShot(0, &app, [&] {
        port->setProperty("text", QString::number(localPort));
        if (!click(join)) app.exit(1);
    });
    QTimer::singleShot(5000, &app, [&] { app.exit(1); });
    return app.exec();
}

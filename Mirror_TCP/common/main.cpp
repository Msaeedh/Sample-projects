#include "endpoint.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Mirror TCP"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    MirrorEndpoint endpoint(MIRROR_SERVER != 0);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("endpoint"), &endpoint);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/mirror/Main.qml")));
    return app.exec();
}

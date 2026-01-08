#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <boost/asio.hpp>
#include <iostream>
int main(int argc, char *argv[]) {
    std::cout << "Program Started!" << std::endl;
    
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    const QUrl url(u"qrc:/qt/qml/Face_reco/common/qml/Main.qml"_qs);
    
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        std::cerr << "Error: QML file could not be loaded!" << std::endl;
        return -1;
    }

    return app.exec();
}
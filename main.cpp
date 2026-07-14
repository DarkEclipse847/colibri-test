#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "fileprocessingmanager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    FileProcessingManager processorManager;
    engine.rootContext()->setContextProperty("fileProcessor", &processorManager);

    QObject::connect(&engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(255); },
        Qt::QueuedConnection);

    engine.loadFromModule("colibri", "Main");

    int result = app.exec();
    processorManager.shutdown();
    return result;
}
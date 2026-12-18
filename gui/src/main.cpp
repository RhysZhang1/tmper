#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFileInfo>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "player_controller.h"
#include "spectrum_item.h"

#ifndef TMPER_VERSION
#define TMPER_VERSION "1.0.0"
#endif

int main(int argc, char *argv[]) {
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("tmper"));
    QApplication::setApplicationDisplayName(QStringLiteral("tmper"));
    QApplication::setOrganizationName(QStringLiteral("tmper"));
    QApplication::setApplicationVersion(QStringLiteral(TMPER_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.rhyszhang1.tmper"));
    QApplication::setWindowIcon(
        QIcon(QStringLiteral(":/qt/qml/TmperGui/resources/io.github.rhyszhang1.tmper.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("tmper — Native KDE Plasma music player"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption daemonBinOpt(QStringLiteral("daemon-bin"),
                                    QStringLiteral("Path to the tmper daemon binary"),
                                    QStringLiteral("path"));
    parser.addOption(daemonBinOpt);
    parser.addPositionalArgument(QStringLiteral("file"),
                                 QStringLiteral("Optional audio file to play on startup"));
    parser.process(app);

    PlayerController controller;
    if (parser.isSet(daemonBinOpt)) {
        controller.setDaemonBinaryHint(parser.value(daemonBinOpt));
    }
    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty()) {
        const QFileInfo info(args.first());
        controller.setStartupFile(info.exists() ? info.canonicalFilePath() : args.first());
    }

    qmlRegisterType<SpectrumItem>("TmperGui", 1, 0, "SpectrumView");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), controller.theme());

    QObject::connect(&controller, &PlayerController::daemonRequestedExit, &app, &QCoreApplication::quit);
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &controller,
                     &PlayerController::disconnectOnly);

    const QUrl mainUrl(QStringLiteral("qrc:/qt/qml/TmperGui/qml/Main.qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(mainUrl);

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    controller.start();
    return app.exec();
}

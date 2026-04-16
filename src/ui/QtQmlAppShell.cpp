#include "ui/QtQmlAppShell.h"
#include "ui/AppBridge.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <QString>

#include <cstdio>

namespace sht {

int runQtQmlAppShell(AppConfig config, std::string configPath, ValidationReport startupReport) {
    // QGuiApplication requires argc/argv; synthesise minimal args.
    static int   argc = 1;
    static const char* argv0 = "sht";
    static char* argv[] = { const_cast<char*>(argv0), nullptr };

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Sound Header Tracker"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setOrganizationName(QStringLiteral("SHT"));

    // Log any startup warnings to stderr (no Qt::Widgets dependency needed).
    for (const auto& issue : startupReport.issues) {
        std::fprintf(stderr, "[SHT] Warning: %s\n", issue.summary.c_str());
    }

    // Bridge owns AppController and exposes properties to QML.
    AppBridge bridge(std::move(config), std::move(configPath));

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("appBridge"), &bridge);

    // Load main window; the QML file decides whether to open ConfigWindow on start.
    const QUrl mainQml(QStringLiteral("qrc:/SHT/src/ui/qml/MainWindow.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [mainQml](QObject* obj, const QUrl& url) {
        if (!obj && url == mainQml) {
            QGuiApplication::exit(-1);
        }
    }, Qt::QueuedConnection);

    engine.load(mainQml);

    return app.exec();
}

} // namespace sht

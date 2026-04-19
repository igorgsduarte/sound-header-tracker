#include "ui/QtQmlAppShell.h"
#include "ui/AppBridge.h"
#include "util/Logger.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>
#include <QString>
#include <QStandardPaths>

#include <cstdio>

namespace sht {

int runQtQmlAppShell(AppConfig config, std::string configPath, ValidationReport startupReport) {
    // Must be set before QGuiApplication is constructed.
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    // QGuiApplication requires argc/argv; synthesise minimal args.
    static int   argc = 1;
    static const char* argv0 = "sht";
    static char* argv[] = { const_cast<char*>(argv0), nullptr };

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Sound Header Tracker"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setOrganizationName(QStringLiteral("SHT"));

    // Open debug log file in %APPDATA%\SHT\sht_debug.txt (Windows) or
    // ~/.local/share/SHT/sht_debug.txt (Linux/macOS).
    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const std::string logPath = (logDir + QStringLiteral("/sht_debug.txt")).toStdString();
    if (!Logger::instance().openLogFile(logPath)) {
        std::fprintf(stderr, "[SHT] Warning: could not open log file: %s\n", logPath.c_str());
    }

    // Log any startup warnings to stderr (no Qt::Widgets dependency needed).
    for (const auto& issue : startupReport.issues) {
        std::fprintf(stderr, "[SHT] Warning: %s\n", issue.summary.c_str());
    }

    // Bridge owns AppController and exposes properties to QML.
    AppBridge bridge(std::move(config), std::move(configPath));

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("appBridge"), &bridge);

    // Load main window; the QML file decides whether to open ConfigWindow on start.
    const QUrl mainQml(QStringLiteral("qrc:/SHT/resources/qml/MainWindow.qml"));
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

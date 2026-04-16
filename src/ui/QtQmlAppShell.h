#pragma once

#include "app/Config.h"
#include "app/Validation.h"
#include <string>

namespace sht {

// Launch the Qt/QML application shell.
// Constructs QGuiApplication, AppController, AppBridge, loads MainWindow.qml.
// Returns the QApplication exit code.
int runQtQmlAppShell(AppConfig config, std::string configPath, ValidationReport startupReport);

} // namespace sht

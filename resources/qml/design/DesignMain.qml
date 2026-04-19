import QtQuick 2.15
import QtQuick.Controls 2.15
import "../"
import "."

// Design-time entry point for Qt Design Studio.
// Opens directly with a MockAppBridge so all UI bindings resolve without C++.
// The .qmlproject sets this file as mainFile.
Item {
    id: root
    width:  380
    height: 460

    MockAppBridge {
        id: mockBridge
    }

    MainWindow {
        bridge: mockBridge
    }
}

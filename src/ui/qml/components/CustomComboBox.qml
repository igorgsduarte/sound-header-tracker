import QtQuick 2.15
import QtQuick.Controls 2.15

// Dark-themed ComboBox with rounded corners.
ComboBox {
    id: root

    implicitHeight: 36
    implicitWidth:  160

    background: Rectangle {
        color:        "#2C2C2E"
        radius:       8
        border.color: "#3A3A3C"
        border.width: 1
    }

    contentItem: Text {
        leftPadding: 10
        text:        root.displayText
        color:       "white"
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
    }

    indicator: Canvas {
        x:      root.width - 20
        y:      (root.height - 8) / 2
        width:  12
        height: 8

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.moveTo(0, 0)
            ctx.lineTo(6, 8)
            ctx.lineTo(12, 0)
            ctx.strokeStyle = "#8E8E93"
            ctx.lineWidth = 1.5
            ctx.stroke()
        }
    }

    popup: Popup {
        y:       root.height + 2
        width:   root.width
        padding: 0

        background: Rectangle {
            color:        "#2C2C2E"
            radius:       8
            border.color: "#3A3A3C"
            border.width: 1
        }

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null

            ScrollIndicator.vertical: ScrollIndicator {}
        }
    }

    delegate: ItemDelegate {
        width:  root.width
        height: 36

        contentItem: Text {
            text:  modelData
            color: "white"
            font.pixelSize: 13
            leftPadding: 10
            verticalAlignment: Text.AlignVCenter
        }

        background: Rectangle {
            color: hovered ? "#3A3A3C" : "transparent"
        }
    }
}

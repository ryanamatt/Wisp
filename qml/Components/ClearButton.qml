// qml/Components/ClearButton.qml

import QtQuick
import "../Colors"
import "../Config"

Rectangle {
    id: clearButton

    signal clicked

    property bool confirmingClear: false
    property real horizontalPadding: 16

    implicitHeight: 22
    implicitWidth: Math.max(64, clearLabel.implicitWidth + horizontalPadding)
    radius: 6
    color: clearHover.hovered ? (confirmingClear ? Colors.colors.hover : Colors.colors.surfaceAlt) : "transparent"
    border.width: 1
    border.color: confirmingClear ? Colors.colors.error : Colors.colors.borderSoft



    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    Timer {
        id: confirmResetTimer
        interval: 2500
        onTriggered: clearButton.confirmingClear = false
    }

    Text {
        id: clearLabel
        anchors.centerIn: parent
        text: clearButton.confirmingClear ? "Confirm?" : "Clear all"
        color: clearButton.confirmingClear ? Colors.colors.error : Colors.colors.foregroundMuted
        font.pixelSize: 11
        font.family: Config.font
    }

    HoverHandler { id: clearHover }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            if (clearButton.confirmingClear) {
                confirmResetTimer.stop()
                clearButton.confirmingClear = false
                clearButton.clicked()
            } else {
                clearButton.confirmingClear = true
                confirmResetTimer.restart()
            }
        }
    }
}

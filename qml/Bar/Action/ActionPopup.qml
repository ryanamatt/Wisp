// qml/bar/Action/ActionPopup.qml

import Quickshell
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import "../../Colors"
import "../../Components"
import "../../Icons"
import "../../WispState"

BarPopup {
    id: root

    signal requestClose()
    property int currentIndex: 0

    function resetSelection() {
        root.currentIndex = 0
    }

    ColumnLayout {
        id: rootLayout

        anchors.centerIn: parent

        RowLayout {
            id: gameModeLayout
            Layout.fillWidth: true

            TintedIcon {
                name: WispState.gameMode ? "ui/gameModeOn" : "ui/gameModeOff"
                tint: Colors.colors.accent
                implicitWidth: rootLayout.width * 0.2
                implicitHeight: width
            }

            ToggleButton {
                id: gameModeButton

                condition: WispState.gameMode
                label: "Game Mode"
                onToggled: WispState.toggleGameMode()
            }

        }

        RowLayout {
            id: idleInhibitLayout
            Layout.fillWidth: true

            TintedIcon {
                name: WispState.idleInhibit ? "ui/coffee" : "ui/moon"
                tint: Colors.colors.accent
                implicitWidth: rootLayout.width * 0.2
                implicitHeight: width
            }

            ToggleButton {
                id: idleInhibitButton

                condition: WispState.idleInhibit
                label: "Inhibit Idle"
                onToggled: WispState.toggleIdleInhibit()
            }
        }

    }

}

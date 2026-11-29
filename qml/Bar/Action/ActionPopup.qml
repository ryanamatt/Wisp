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

            Image {
                id: gameModeImage

                source: WispState.gameMode ? Icons.getIcon("ui/gameModeOn") :
                    Icons.getIcon("ui/gameModeOff")
                sourceSize.width: width * Screen.devicePixelRatio
                sourceSize.height: height * Screen.devicePixelRatio

                Layout.preferredWidth: rootLayout.width * 0.2
                Layout.preferredHeight: width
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

            Image {
                id: idleInhibitImage
                source: WispState.idleInhibit ? Icons.getIcon("ui/coffee") :
                    Icons.getIcon("ui/moon")
                sourceSize.width: width * Screen.devicePixelRatio
                sourceSize.height: height * Screen.devicePixelRatio

                Layout.preferredWidth: rootLayout.width * 0.2
                Layout.preferredHeight: width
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

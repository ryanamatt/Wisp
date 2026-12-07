// qml/OSD/OSDMic.qml

import QtQuick
import "../Icons"
import Wisp.Audio

OSDBase {
    id: root

    readonly property bool muted: Audio.sourceMuted

    onMutedChanged: root.show()

    icon: muted ? "audio/micOff" : "audio/mic"

    showBar: false
    valueText: muted ? "Muted" : "Unmuted"
}

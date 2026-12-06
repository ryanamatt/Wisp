// qml/OSD/OSDCharging.qml

import QtQuick
import "../Icons"
import Wisp.Battery

OSDBase {
    id: root

    Connections {
        target: Battery
        function onDeviceChargingChanged(name, icon, percent, charging) {
            root.icon = icon
            root.barValue = percent
            root.valueText = percent + "%"
            root.show()
        }
    }

    showBar: true
}


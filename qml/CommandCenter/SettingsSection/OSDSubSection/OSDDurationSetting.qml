// qml/CommandCenter/SettingsSection/OSDSubSection/OSDDurationSetting.qml

import QtQuick
import "../../../Config"
import "../SettingsComponents"

SettingItem {
    id: root
    name: "OSD Duration (ms)"

    SettingTextField {
        settingText: root.name
        textFieldText: Config.pendingOSDDurationMs
        textFieldPlaceholder: "1000"
        modified: Config.pendingOSDDurationMs !== Config.osdDurationMs
        previewText: "OSD's stay for " + (Config.pendingOSDDurationMs / 1000).toFixed(1) + "s"

        onEditingFinished: (text) => Config.stageOSDDurationMs(parseInt(text, 10))
        onAccepted: (text) => Config.stageOSDDurationMs(parseInt(text, 10))
    }
}

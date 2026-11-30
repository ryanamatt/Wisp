// qml/CommandCenter/SettingsSection/RunnerSubSection/BrowserSetting.qml

import QtQuick
import "../../../Config"
import "../SettingsComponents"

SettingItem {
    id: root
    name: "Browser"

    SettingTextField {
        settingText: root.name
        textFieldText: Config.pendingRunnerBrowser
        textFieldPlaceholder: Config.pendingRunnerBrowser
        modified: Config.pendingRunnerBrowser !== Config.runnerBrowser

        onEditingFinished: (text) => Config.stageRunnerBrowser(text)
        onAccepted: (text) => Config.stageRunnerBrowser(text)
    }
}


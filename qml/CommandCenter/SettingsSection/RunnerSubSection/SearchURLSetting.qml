// qml/CommandCenter/SettingsSection/RunnerSubSection/SearchURLSetting.qml

import QtQuick
import "../../../Config"
import "../SettingsComponents"

SettingItem {
    id: root
    name: "Search URl"

    SettingTextField {
        settingText: root.name
        textFieldText: Config.pendingRunnerSearchUrl
        textFieldPlaceholder: Config.pendingRunnerSearchUrl
        modified: Config.pendingRunnerSearchUrl !== Config.runnerSearchUrl

        onEditingFinished: (text) => Config.stageRunnerSearchUrl(text)
        onAccepted: (text) => Config.stageRunnerSearchUrl(text)
    }
}


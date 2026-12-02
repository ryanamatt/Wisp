// qml/CommandCenter/SettingsSection/ThemeSubSection/WallpaperShuffleTimeMinSetting.qml

import QtQuick
import "../../../Config"
import "../SettingsComponents"

SettingItem {
    id: root
    name: "Time to Shuffle"

    SettingTextField {
        settingText: root.name
        textFieldText: Config.pendingShuffleWallpaperTimeMin
        textFieldPlaceholder: "10"
        modified: Config.pendingShuffleWallpaperTimeMin !== Config.shuffleWallpaperTimeMin
        previewText: "Shuffle every " + Config.pendingShuffleWallpaperTimeMin + " minutes"

        onEditingFinished: (text) => Config.stageShuffleWallpaperTimeMin(parseInt(text, 10))
        onAccepted: (text) => Config.stageShuffleWallpaperTimeMin(parseInt(text, 10))
    }
}

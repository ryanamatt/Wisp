// qml/CommandCenter/SettingsSection/ThemeSubSection/WallpaperShuffleSetting.qml

import QtQuick
import "../../../Config"
import "../SettingsComponents"

SettingItem {
    id: root
    name: "Shuffle Wallpaper"

    SettingToggle {
        settingText: root.name
        description: "Shuffle Wallpaper on a Timer"
        checked: Config.pendingShuffleWallpaper
        modified: Config.pendingShufflewallpaper !== Config.wallpaper
        onToggled: (value) => Config.stageShuffleWallpaper(value)
    }
}

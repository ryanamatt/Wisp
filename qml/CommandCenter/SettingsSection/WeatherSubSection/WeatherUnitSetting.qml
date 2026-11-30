// qml/CommandCenter/SettingsSection/WeatherSubSection/WeatherUnitSetting.qml

import QtQuick
import "../../../Config"
import "../SettingsComponents"

SettingItem {
    id: root
    name: "Weather Unit"

    readonly property var presets: [
        { label: "Fahrenheit", value: "fahrenheit" },
        { label: "Celsius", value: "celsius" }
    ]

    SettingComboBox {
        settingText: root.name
        pendingValue: Config.pendingWeatherUnit
        modified: Config.pendingWeatherUnit !== Config.weatherUnit
        presets: root.presets
        onActivated: (value) => Config.stageWeatherUnit(value)
    }
}



// qml/Config/Config.qml

pragma Singleton

import QtQuick
import Quickshell
import Quickshell.Io
import Wisp.Battery
import Wisp.Time

Singleton {
    id: config

    function envBool(name, fallback) {
        const v = Quickshell.env(name)
        if (v === "true" || v === "1") return true
        if (v === "false" || v === "0") return false
        return fallback
    }

    function envInt(name, fallback) {
        const v = parseInt(Quickshell.env(name))
        if (isNaN(v)) return fallback
        return v
    }

    function envFloat(name, fallback) {
        const v = parseFloat(Quickshell.env(name))
        if (isNaN(v)) return fallback
        return v

    }

    readonly property string home: Quickshell.env("HOME")

    // Expands a leading "~" (bare, or followed by "/") to $HOME. Anything
    // else, including "~otheruser/..." or a "~" mid-path, is left alone.
    function expandPath(path) {
        if (typeof path !== "string") return path
        if (path === "~") return home
        if (path.startsWith("~/")) return home + path.slice(1)
        return path
    }
    readonly property string xdgConfigHome: Quickshell.env("XDG_CONFIG_HOME")
    readonly property string configDir: xdgConfigHome ? xdgConfigHome + "/wisp" : home + "/.config/wisp"
    readonly property string configPath: Quickshell.env("WISP_CONFIG_PATH")
        || configDir + "config.json"

    property string timeFormat: Quickshell.env("WISP_TIME_FORMAT") || "ddd MMM d hh:mm:ss AP"
    property string pendingTimeFormat: timeFormat

    property string barOrientation: Quickshell.env("WISP_BAR_ORIENTATION") || "top"
    property string pendingBarOrientation: barOrientation

    property string font: Quickshell.env("WISP_FONT") || "Noto Sans"
    property string pendingFont: font

    property bool getWeatherFromIp: envBool("WISP_GET_WEATHER_FROM_IP", false)
    property bool pendingGetWeatherFromIp: getWeatherFromIp

    property string weatherCity: Quickshell.env("WISP_WEATHER_CITY") || ""
    property string pendingWeatherCity: weatherCity

    property string weatherUnit: Quickshell.env("WISP_WEATHER_UNIT") || "celsius"
    property string pendingWeatherUnit: weatherUnit

    property string wallpaperDirectory: expandPath(Quickshell.env("WISP_WALLPAPER_DIR") || "~/Pictures/wallpapers")
    property string pendingWallpaperDirectory: wallpaperDirectory

    property bool runMatugen: envBool("WISP_RUN_MATUGEN", false)
    property bool pendingRunMatugen: runMatugen

    property bool shuffleWallpaper: envBool("WISP_WALLPAPER_SHUFFLE", false);
    property bool pendingShuffleWallpaper: shuffleWallpaper

    property int shuffleWallpaperTimeMin: envInt("WISP_WALLPAPER_SHUFFLE_TIME", 10)
    property int pendingShuffleWallpaperTimeMin: shuffleWallpaperTimeMin

    property bool packagesNotifyOnStartUp: envBool("WISP_PACKAGES_NOTIFY_ON_STARTUP", false)
    property bool pendingPackagesNotifyOnStartUp: packagesNotifyOnStartUp

    property bool packagesNotifyEveryDay: envBool("WISP_PACKAGES_NOTIFY_EVERY_DAY", false)
    property bool pendingPackagesNotifyEveryDay: packagesNotifyEveryDay

    property int batteryWarnPerc: envInt("WISP_BATTERY_WARN_PERC", 30)
    property int pendingBatteryWarnPerc: batteryWarnPerc

    property bool batteryAutoPowerSaver: envBool("WISP_BATTERY_AUTO_POWER_SAVER", false)
    property bool pendingBatteryAutoPowerSaver: batteryAutoPowerSaver

    property int notificationToastMs: envInt("WISP_NOTIFICATION_TOAST_MS", 2000)
    property int pendingNotificationToastMs: notificationToastMs

    property string jokesFilePath: expandPath(Quickshell.env("WISP_JOKES_FILE") || configDir + "/jokes.txt")
    property string pendingJokesFilePath: jokesFilePath

    property int osdDurationMs: envInt("WISP_OSD_DURATION", 1000)
    property int pendingOSDDurationMs: osdDurationMs

    property string osdOrientation: Quickshell.env("WISP_OSD_ORIENTATION") || "bottom"
    property string pendingOSDOrientation: osdOrientation

    property double osdScaleSize: envFloat("WISP_OSD_SCALE_SIZE", 1.0)
    property double pendingOSDScaleSize: osdScaleSize

    // Empty means "use the system default browser" (xdg-open).
    property string runnerBrowser: Quickshell.env("WISP_RUNNER_BROWSER") || ""
    property string pendingRunnerBrowser: runnerBrowser

    // URL template for Runner web search. "%s" is replaced with the query.
    property string runnerSearchUrl: Quickshell.env("WISP_RUNNER_SEARCH_URL") || "https://duckduckgo.com/?q=%s"
    property string pendingRunnerSearchUrl: runnerSearchUrl

    // True whenever a staged setting differs from what's currently live.
    readonly property bool dirty: pendingTimeFormat !== timeFormat ||
                                  pendingBarOrientation !== barOrientation ||
                                  pendingFont !== font ||
                                  pendingGetWeatherFromIp !== getWeatherFromIp ||
                                  pendingWeatherCity !== weatherCity ||
                                  pendingWeatherUnit !== weatherUnit ||
                                  pendingWallpaperDirectory !== wallpaperDirectory ||
                                  pendingRunMatugen !== runMatugen ||
                                  pendingShuffleWallpaper !== shuffleWallpaper ||
                                  pendingShuffleWallpaperTimeMin !== shuffleWallpaperTimeMin ||
                                  pendingPackagesNotifyOnStartUp !== packagesNotifyOnStartUp ||
                                  pendingPackagesNotifyEveryDay !== packagesNotifyEveryDay ||
                                  pendingBatteryWarnPerc !== batteryWarnPerc ||
                                  pendingBatteryAutoPowerSaver !== batteryAutoPowerSaver ||
                                  pendingNotificationToastMs !== notificationToastMs ||
                                  pendingJokesFilePath !== jokesFilePath ||
                                  pendingOSDDurationMs !== osdDurationMs ||
                                  pendingOSDOrientation !== osdOrientation ||
                                  pendingOSDScaleSize !== osdScaleSize ||
                                  pendingRunnerBrowser !== runnerBrowser ||
                                  pendingRunnerSearchUrl !== runnerSearchUrl

    // Called by settings UI as the user picks a new value.
    function stageTimeFormat(format) {
        pendingTimeFormat = format
    }

    function stageBarOrientation(orientation) {
        pendingBarOrientation = orientation
    }

    function stageFont(font) {
        pendingFont = font
    }

    function stageGetWeatherFromIp(enabled) {
        pendingGetWeatherFromIp = enabled
    }

    function stageWeatherCity(city) {
        pendingWeatherCity = city
    }

    function stageWeatherUnit(unit) {
        pendingWeatherUnit = unit
    }

    function stageWallpaperDirectory(dir) {
        pendingWallpaperDirectory = dir
    }

    function stageRunMatugen(enabled) {
        pendingRunMatugen = enabled
    }

    function stageShuffleWallpaper(enabled) {
        pendingShuffleWallpaper = enabled
    }

    function stageShuffleWallpaperTimeMin(min) {
        if (isNaN(min)) return
        pendingShuffleWallpaperTimeMin = Math.max(0, Math.min(min, Number.MAX_SAFE_INTEGER))
    }

    function stagePackagesNotifyOnStartUp(enabled) {
        pendingPackagesNotifyOnStartUp = enabled
    }

    function stagePackagesNotifyEveryDay(enabled) {
        pendingPackagesNotifyEveryDay = enabled
    }

    function stageBatteryWarnPerc(perc) {
        if (!isNan(perc)) return
        pendingBatteryWarnPerc = Math.max(0, Math.min(perc, 100))
    }

    function stageBatteryAutoPowerSaver(enabled) {
        pendingBatteryAutoPowerSaver = enabled
    }

    function stageNotificationToastMs(ms) {
        if (isNaN(ms)) return
        pendingNotificationToastMs = Math.max(500, Math.min(60000, ms))
    }

    function stageJokesFilePath(path) {
        pendingJokesFilePath = path
    }

    function stageOSDDurationMs(ms) {
        if (isNaN(ms)) return
        pendingOSDDurationMs = Math.max(0, Math.min(ms, Number.MAX_SAFE_INTEGER))
    }

    function stageOSDOrientation(orientation) {
        pendingOSDOrientation = orientation
    }

    function stageOSDScaleSize(size) {
        if (!isNaN(size)) return
        pendingOSDScaleSize = Math.max(0, Math.min(size, 4.0))
    }

    function stageRunnerBrowser(browser) {
        pendingRunnerBrowser = browser
    }

    function stageRunnerSearchUrl(url) {
        pendingRunnerSearchUrl = url
    }

    function discardChanges() {
        pendingTimeFormat = timeFormat
        pendingBarOrientation = barOrientation
        pendingFont = font
        pendingGetWeatherFromIp = getWeatherFromIp
        pendingWallpaperDirectory = wallpaperDirectory
        pendingRunMatugen = runMatugen
        pendingShuffleWallpaper = shuffleWallpaper
        pendingShuffleWallpaperTimeMin = shuffleWallpaperTimeMin
        pendingWeatherCity = weatherCity
        pendingWeatherUnit = weatherUnit
        pendingPackagesNotifyOnStartUp = packagesNotifyOnStartUp
        pendingPackagesNotifyEveryDay = packagesNotifyEveryDay
        pendingBatteryWarnPerc = batteryWarnPerc
        pendingBatteryAutoPowerSaver = batteryAutoPowerSaver
        pendingNotificationToastMs = notificationToastMs
        pendingJokesFilePath = jokesFilePath
        pendingOSDDurationMs = osdDurationMs
        pendingOSDOrientation = osdOrientation
        pendingOSDScaleSize = osdScaleSize
        pendingRunnerBrowser = runnerBrowser
        pendingRunnerSearchUrl = runnerSearchUrl
    }

    // Applies every pending setting to the live bar and rewrites
    // config.json, leaving unrelated keys (font, wallpaper, ...) as
    // they were.
    function save() {
        if (!dirty) return

        timeFormat = pendingTimeFormat
        Time.setFormatOverride(timeFormat)
        barOrientation = pendingBarOrientation
        font = pendingFont
        getWeatherFromIp = pendingGetWeatherFromIp
        weatherCity = pendingWeatherCity
        weatherUnit = pendingWeatherUnit
        wallpaperDirectory = expandPath(pendingWallpaperDirectory)
        pendingWallpaperDirectory = wallpaperDirectory
        runMatugen = pendingRunMatugen
        shuffleWallpaper = pendingShuffleWallpaper
        shuffleWallpaperTimeMin = pendingShuffleWallpaperTimeMin
        packagesNotifyOnStartUp = pendingPackagesNotifyOnStartUp
        packagesNotifyEveryDay = pendingPackagesNotifyEveryDay
        batteryWarnPerc = pendingBatteryWarnPerc
        Battery.warnPercent = batteryWarnPerc
        batteryAutoPowerSaver = pendingBatteryAutoPowerSaver
        Battery.autoPowerSaver = batteryAutoPowerSaver
        notificationToastMs = pendingNotificationToastMs
        jokesFilePath = expandPath(pendingJokesFilePath)
        pendingJokesFilePath = jokesFilePath
        osdDurationMs = pendingOSDDurationMs
        osdOrientation = pendingOSDOrientation
        osdScaleSize = pendingOSDScaleSize
        runnerBrowser = pendingRunnerBrowser
        runnerSearchUrl = pendingRunnerSearchUrl

        try {
            const raw = configFile.text()
            const parsed = raw.length > 0 ? JSON.parse(raw) : {}

            if (!parsed.bar || typeof parsed.bar !== "object") parsed.bar = {}
            parsed.bar.timeFormat = timeFormat
            parsed.bar.orientation = barOrientation

            if (!parsed.font) parsed.font = {}
            parsed.font = font

            if (!parsed.weather || typeof parsed.weather !== "object") parsed.weather = {}
            parsed.weather.getWeatherFromIp = getWeatherFromIp
            parsed.weather.weatherCity = weatherCity
            parsed.weather.weatherUnit = weatherUnit

            if (!parsed.wallpaper || typeof parsed.wallpaper !== "object") parsed.wallpaper = {}
            parsed.wallpaper.directory = wallpaperDirectory
            parsed.wallpaper.runMatugen = runMatugen
            parsed.wallpaper.shuffleWallpaper = shuffleWallpaper
            parsed.wallpaper.shuffleTimeMin = shuffleWallpaperTimeMin

            if (!parsed.packages || typeof parsed.packages !== "object") parsed.packages = {}
            parsed.packages.notifyOnStartUp = packagesNotifyOnStartUp
            parsed.packages.notifyEveryDay = packagesNotifyEveryDay

            if (!parsed.battery || typeof parsed.battery !== "object") parsed.battery = {}
            parsed.battery.warnPercentage = batteryWarnPerc
            parsed.battery.autoPowerSaver = batteryAutoPowerSaver

            if (!parsed.notifications || typeof parsed.notifications !== "object") parsed.notifications = {}
            parsed.notifications.toastDurationMs = notificationToastMs

            if (!parsed.welcome || typeof parsed.welcome !== "object") parsed.welcome = {}
            parsed.welcome.jokesFile = jokesFilePath

            if (!parsed.osd || typeof parsed.osd !== "object") parsed.osd = {}
            parsed.osd.durationMs = osdDurationMs
            parsed.osd.orientation = osdOrientation
            parsed.osd.scaleSize = osdScaleSize

            if (!parsed.runner || typeof parsed.runner !== "object") parsed.runner = {}
            parsed.runner.browser = runnerBrowser
            parsed.runner.searchUrl = runnerSearchUrl

            configFile.setText(JSON.stringify(parsed, null, 4))
        } catch (e) {
            console.warn("Config: failed to save config.json:", e)
        }
    }

    FileView {
        id: configFile
        path: config.configPath
        blockLoading: true
        watchChanges: true
        onFileChanged: reload()
    }
}

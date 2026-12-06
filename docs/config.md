# Wisp Config

This document covers every option available in `config.json`.

Wisp reads its config from `~/.config/wisp/config.json` (or `$XDG_CONFIG_HOME/wisp/config.json`), or from whatever path you pass with the `-c` flag. A missing file, missing keys, wrong types, or out-of-range values all fall back to defaults with a logged warning, so a bad config never stops Wisp from starting.

Config is read once at start, so changes only apply after a `wisp reload`. You can also edit everything from the Settings Section of the Command Center. See [features.md](features.md#settings-section).

An example with every default is in [config/config.json](config/config.json).

## Table of Contents

- [Top Level](#top-level)
- [bar](#bar)
- [weather](#weather)
- [wallpaper](#wallpaper)
- [packages](#packages)
- [battery](#battery)
- [notifications](#notifications)
- [welcome](#welcome)
- [osd](#osd)
- [runner](#runner)

## Top Level

### schemaVersion

Default: `1`

The version of the config file's structure. If the layout of `config.json` ever changes (for example a key is renamed, moved, or removed), this number lets Wisp tell which layout your file follows so older configs keep working. Right now the only version is `1`, so leave it as is unless the release notes say otherwise. Like every other option, a missing or invalid value falls back to the default with a logged warning.

### font

Default: `"Noto Sans"`

The font family used across the whole shell. The font needs to be installed on your system or Qt will fall back to something else.

## bar

### bar.timeFormat

Default: `"ddd MMM d hh:mm:ss AP"`

The format string for the time shown in the Time/Workspace Widget. It uses Qt's date/time format codes, so `ddd` is the short day name, `MMM` is the short month, `hh:mm:ss` is the time and `AP` adds AM/PM. The default looks like `Tue Nov 17 09:41:07 AM`.

### bar.orientation

Default: `"top"`

Which edge of the screen the bar sits on. Use `"top"` or `"bottom"`.

## weather

### weather.getWeatherFromIp

Default: `false`

When `true`, Wisp works out your location from your IP address and uses it for the Weather Widget. Needs `curl`.

### weather.weatherCity

Default: `""`

The city to get weather for when `getWeatherFromIp` is `false`. Set this to your city name (for example `"Minneapolis"`).

### weather.weatherUnit

Default: "celsius"

The unit to get temperature in. `celsius` or `fahrenheit`.

## wallpaper

### wallpaper.directory

Default: `"~/Pictures/wallpapers"`

The folder the Theme Switcher pulls its wallpaper gallery from.

### wallpaper.runMatugen

Default: `false`

Whether `matugen` runs after you pick a wallpaper to regenerate the theme colors. If this is off, the wallpaper changes but the theme stays as is.

### wallpaper.shuffleWallpaper

Default: false

Whether or not Wisp should change your wallpaper (or shuffle through them) in a slide show like format. So every so minutes configured below a new wallpaper is chosen at random and shuffled.

### wallpaper.shuffleWallaperMin

Default: 10

The length of time in minutes to wait before changing wallpaper if shuffled is enabled. Clamped between 0 and 2^31 - 1.

## packages

### packages.notifyOnStartUp

Default: `false`

Sends a notification about pending package updates (yay and flatpak) every time Wisp starts.

### packages.notifyEveryDay

Default: `false`

Sends a notification about pending package updates once a day.

## battery

### battery.warnPercentage

Default: `30`

The battery percentage at which Wisp warns you that you are running low. Clamped between 0 and 100.

### battery.autoPowerSaver

Default: `false`

Automatically switches to the power saver profile when the battery is low. You can still change profiles by hand from the Battery Widget popup.

## notifications

### notifications.toastDurationMs

Default: `2000`

How long a notification toast stays on screen, in milliseconds. Clamped between 0 and 60000.

## welcome

### welcome.jokesFile

Default: `"/usr/share/wisp/config/jokes.txt"`

Path to the text file the Welcome Section pulls its joke from. Point it at your own file to use your own jokes. The example `config.json` uses a personal path, so change it if you copy it.

## osd

### osd.durationMs

Default: `1000`

How long an On Screen Display stays visible after its value changes, in milliseconds. Clamped between 0 2^31 - 1.

### osd.orientation

Default: `"bottom"`

Which edge of the screen the OSD shows up on. Use `"top"` or `"bottom"`.

### osd.scaleSize

Default: `1.0`

A multiplier for the size of the OSD. `1.0` is normal, `1.5` is 50% bigger, `0.75` is a quarter smaller. Clamped between 0 and 4.0.

## runner

### runner.browser

Default: `""`

The browser command the Runner uses for Search Mode. Leave it empty to use your system default browser (opened with `xdg-open`). Set it to a command such as `"firefox"` or `"brave"` to always use a specific browser. Extra arguments are allowed and are split on spaces, so `"firefox --private-window"` works. The search URL is added as the last argument.

### runner.searchUrl

Default: `"https://duckduckgo.com/?q=%s"`

The URL template Search Mode uses. `%s` is replaced with your URL encoded search text. If the template has no `%s`, the search text is added to the end of the URL. For example, `"https://www.google.com/search?q=%s"` searches Google and `"https://search.brave.com/search?q=%s"` searches Brave.

## Adding a New Option

If you are adding a setting, see the [Configuration section of architecture.md](architecture.md#configuration) for the steps, and add it to this document too. If your change is a breaking change to the config structure (renaming, moving, or removing a key), bump `schemaVersion` as well. Adding a new optional setting does not need a bump, since missing keys already fall back to defaults.

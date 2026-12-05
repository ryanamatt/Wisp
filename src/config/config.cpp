// src/config/config.cpp

#include "config.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>

#include <nlohmann/json.hpp>

#include <env.hpp>
#include <logging/log.hpp>

namespace wisp::config {

namespace {

// Value of an environment variable, or nullopt if it is unset or empty.
std::optional<std::string> nonEmptyEnv(const char *name) {
    const char *value = std::getenv(name);
    if (value == nullptr || *value == '\0') return std::nullopt;
    return std::string(value);
}

// Expands a leading '~' to $HOME. Returns the path unchanged if it has no
// leading '~' or if $HOME is unavailable.
std::string expandHome(const std::string &path) {
    const bool isHomeOnly = path == "~";
    const bool isHomeRelative = path.rfind("~/", 0) == 0;
    if (!isHomeOnly && !isHomeRelative) return path;

    const auto home = nonEmptyEnv("HOME");
    if (!home) return path;
    return isHomeOnly ? *home : *home + path.substr(1);
}

// Reads j[key] into `out` if it is a boolean. Otherwise warns and leaves
// `out` untouched. `label` is the dotted config path used in the warning.
void readBool(const nlohmann::json &j, const char *key, const std::string &label, bool &out) {
    if (!j.contains(key)) return;
    if (j[key].is_boolean()) {
        out = j[key].get<bool>();
    } else {
        wisp::log::warning("config", label + " must be a boolean, ignoring");
    }
}

void readInt(const nlohmann::json &j, const char *key, const std::string &label, int &out, int min, int max) {
    if (!j.contains(key)) return;
    if (!j[key].is_number_integer()) {
        wisp::log::warning("config", label + " must be an int, ignoring");
        return;
    }
    const double value = j[key].get<double>();
    if (value < min || value > max) {
        wisp::log::warning("config", label + " must be between " + std::to_string(min) + " and " + std::to_string(max) +
                                         ", ignoring");
        return;
    }
    out = static_cast<int>(value);
}

void readDouble(const nlohmann::json &j, const char *key, const std::string &label, double &out, double min,
                double max) {
    if (!j.contains(key)) return;
    if (!j[key].is_number()) {
        wisp::log::warning("config", label + " must be a number, ignoring");
        return;
    }
    const double value = j[key].get<double>();
    if (value < min || value > max) {
        wisp::log::warning("config", label + " must be written between " + std::to_string(min) + " and " +
                                         std::to_string(max) + ", ignoring");
        return;
    }
    out = value;
}

void readStr(const nlohmann::json &j, const char *key, const std::string &label, std::string &out) {
    if (!j.contains(key)) return;
    if (!j[key].is_string()) {
        wisp::log::warning("config", label + " must be a string, ignoring");
        return;
    }
    const std::string value = j[key].get<std::string>();
    out = value;
}

void readPath(const nlohmann::json &j, const char *key, const std::string &label, std::string &out,
              const std::string &defaultPath) {
    if (!j.contains(key)) return;
    if (!j[key].is_string()) {
        wisp::log::warning("config", label + " must be a string, ignoring");
        return;
    }
    const std::string value = j[key].get<std::string>();
    out = value.empty() ? defaultPath : expandHome(value);
}

// Reads the top-level "schemaVersion" and warns if it does not match what
// this build understands. A missing key is treated as the current version
// so configs written before the key existed keep working silently.
// Loading always continues; this is advisory only.
void checkSchemaVersion(const nlohmann::json &j, int &out) {
    if (!j.contains("schemaVersion")) return;

    if (!j["schemaVersion"].is_number_integer()) {
        wisp::log::warning("config", "schemaVersion must be an int, assuming " + std::to_string(kCurrentSchemaVersion));
        return;
    }

    const int version = j["schemaVersion"].get<int>();
    out = version;

    if (version > kCurrentSchemaVersion) {
        wisp::log::warning("config", "schemaVersion " + std::to_string(version) + " is newer than supported version " +
                                         std::to_string(kCurrentSchemaVersion) + ", some options may be ignored");
    } else if (version < kCurrentSchemaVersion) {
        wisp::log::warning("config", "schemaVersion " + std::to_string(version) + " is invalid or outdated, expected " +
                                         std::to_string(kCurrentSchemaVersion));
    }
}

void exportEnv(const Config &cfg, const std::string &path) {
    setenv(wisp::env::kConfigPath, path.c_str(), 1);
    setenv(wisp::env::kSchemaVersion, std::to_string(cfg.schemaVersion).c_str(), 1);

    setenv(wisp::env::kTimeFormat, cfg.timeFormat.c_str(), 1);
    setenv(wisp::env::kBarOrientation, cfg.barOrientation.c_str(), 1);

    setenv(wisp::env::kFont, cfg.font.c_str(), 1);

    setenv(wisp::env::kGetWeatherFromIp, cfg.getWeatherFromIp ? "true" : "false", 1);
    setenv(wisp::env::kWeatherCity, cfg.weatherCity.c_str(), 1);
    setenv(wisp::env::kWeatherUnit, cfg.weatherUnit.c_str(), 1);

    setenv(wisp::env::kWallpaperDir, cfg.wallpaperDir.c_str(), 1);
    setenv(wisp::env::kRunMatugen, cfg.runMatguen ? "true" : "false", 1);
    setenv(wisp::env::kWallpaperShuffle, cfg.wallpaperShuffle ? "true" : "false", 1);
    setenv(wisp::env::kWallpaperShuffleTimeMin, std::to_string(cfg.wallpaperShuffleTimeMin).c_str(), 1);

    setenv(wisp::env::kPackagesNotifyOnStartUp, cfg.packagesNotifyOnStartUp ? "true" : "false", 1);
    setenv(wisp::env::kPackagesNotifyEveryDay, cfg.packagesNotifyEveryDay ? "true" : "false", 1);

    setenv(wisp::env::kBatteryWarnPerc, std::to_string(cfg.batteryWarnPerc).c_str(), 1);
    setenv(wisp::env::kBatteryAutoPowerSaver, cfg.batteryAutoPowerSaver ? "true" : "false", 1);

    setenv(wisp::env::kNotificationToastMs, std::to_string(cfg.notificationToastMs).c_str(), 1);

    setenv(wisp::env::kJokesFile, cfg.jokesFile.c_str(), 1);

    setenv(wisp::env::kOSDDurationMs, std::to_string(cfg.osdDurationMs).c_str(), 1);
    setenv(wisp::env::kOSDOrientation, cfg.osdOrientation.c_str(), 1);
    setenv(wisp::env::kOSDScaleSize, std::to_string(cfg.osdScaleSize).c_str(), 1);

    setenv(wisp::env::kRunnerBrowser, cfg.runnerBrowser.c_str(), 1);
    setenv(wisp::env::kRunnerSearchURL, cfg.runnerSearchURL.c_str(), 1);
}

} // namespace

std::string defaultPath() {
    if (const auto xdgConfig = nonEmptyEnv("XDG_CONFIG_HOME")) { return *xdgConfig + "/wisp/config.json"; }
    if (const auto home = nonEmptyEnv("HOME")) { return *home + "/.config/wisp/config.json"; }
    return "";
}

std::string defaultColorsPath() {
    const std::string cfg = defaultPath();
    if (cfg.empty()) { return ""; }
    return (std::filesystem::path(cfg).parent_path() / "colors.json").string();
}

Config load(const std::string &path) {
    const auto home = nonEmptyEnv("HOME");
    const std::string defaultWallpaper = home ? *home + "/" + kDefaultWallpaperSubdir : "";
    const std::string defaultJokes = home ? *home + "/.config/wisp/" + kDefaultJokesFile : "";

    Config cfg;
    cfg.wallpaperDir = defaultWallpaper;
    cfg.jokesFile = defaultJokes;

    std::ifstream in(path);
    if (!in.is_open()) {
        // No config file present -- not an error, just run with defaults.
        exportEnv(cfg, path);
        return cfg;
    }

    nlohmann::json j;
    try {
        in >> j;
    } catch (const nlohmann::json::parse_error &e) {
        wisp::log::error("config", "failed to parse config at " + path + ": " + e.what());
        wisp::log::info("config", "falling back to defaults");
        exportEnv(cfg, path);
        return cfg;
    }

    checkSchemaVersion(j, cfg.schemaVersion);

    if (j.contains("bar") && j["bar"].is_object()) {
        const auto &bar = j["bar"];
        readStr(bar, "timeFormat", "bar.timeFormat", cfg.timeFormat);
        readStr(bar, "orientation", "bar.orientation", cfg.barOrientation);
    }

    readStr(j, "font", "font", cfg.font);

    if (j.contains("weather") && j["weather"].is_object()) {
        const auto &weather = j["weather"];
        readBool(weather, "getWeatherFromIp", "weather.getWeatherFromIp", cfg.getWeatherFromIp);
        readStr(weather, "weatherCity", "weather.weatherCity", cfg.weatherCity);
        readStr(weather, "weatherUnit", "weather.weatherUnit", cfg.weatherUnit);
    }

    if (j.contains("wallpaper") && j["wallpaper"].is_object()) {
        const auto &wallpaper = j["wallpaper"];
        readPath(wallpaper, "directory", "wallpaper.directory", cfg.wallpaperDir, defaultWallpaper);
        readBool(wallpaper, "runMatugen", "wallpaper.runMatugen", cfg.runMatguen);
        readBool(wallpaper, "shuffleWallpaper", "wallpaper.shuffleWallpaper", cfg.wallpaperShuffle);
        readInt(wallpaper, "shuffleTimeMin", "wallpaper.shuffledTimeMin", cfg.wallpaperShuffleTimeMin, 0,
                std::numeric_limits<int>::max());
    }

    if (j.contains("packages") && j["packages"].is_object()) {
        const auto &packages = j["packages"];
        readBool(packages, "notifyOnStartUp", "packages.notifyOnStartUp", cfg.packagesNotifyOnStartUp);
        readBool(packages, "notifyEveryDay", "packages.notifyEveryDay", cfg.packagesNotifyEveryDay);
    }

    if (j.contains("battery") && j["battery"].is_object()) {
        const auto &battery = j["battery"];
        readInt(battery, "warnPercentage", "battery.warnPercentage", cfg.batteryWarnPerc, 0, 100);
        readBool(battery, "autoPowerSaver", "battery.autoPowerSaver", cfg.batteryAutoPowerSaver);
    }

    if (j.contains("notifications") && j["notifications"].is_object()) {
        const auto &notifications = j["notifications"];
        readInt(notifications, "toastDurationMs", "notifications.toastDurationMs", cfg.notificationToastMs, 500, 60000);
    }

    if (j.contains("welcome") && j["welcome"].is_object()) {
        const auto &welcome = j["welcome"];
        readPath(welcome, "jokesFile", "welcome.jokesFile", cfg.jokesFile, defaultJokes);
    }

    if (j.contains("osd") && j["osd"].is_object()) {
        const auto &osd = j["osd"];
        readInt(osd, "duration", "osd.durationMs", cfg.osdDurationMs, 0, std::numeric_limits<int>::max());
        readStr(osd, "orientation", "osd.orientation", cfg.osdOrientation);
        readDouble(osd, "scaleSize", "osd.scaleSize", cfg.osdScaleSize, 0.0, 4.0);
    }

    if (j.contains("runner") && j["runner"].is_object()) {
        const auto &runner = j["runner"];
        readStr(runner, "browser", "runner.browser", cfg.runnerBrowser);
        readStr(runner, "searchUrl", "runner.searchUrl", cfg.runnerSearchURL);
    }

    exportEnv(cfg, path);
    return cfg;
}

} // namespace wisp::config

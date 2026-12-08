// src/logging/log.cpp

#include "log.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/stat.h>

namespace wisp::log {

namespace {

// Log files past this size get rotated to wisp.log.old the next time
// the process starts, so a long-running bar doesn't grow an unbounded
// file.
constexpr std::uintmax_t kMaxLogFileBytes = 5ULL * 1024 * 1024;

std::mutex g_mutex;
std::optional<std::ofstream> g_file;
std::filesystem::path g_path;
bool g_writable = false;
bool g_initialized = false;
// Identity of the file to open so a rotation by another process (e.g.g quickshell) can be detected
dev_t g_dev = 0;
ino_t g_ino = 0;

std::optional<std::string> nonEmptyEnv(const char *name) {
    const char *value = std::getenv(name);
    if (value == nullptr || *value == '\0') return std::nullopt;
    return std::string(value);
}

std::filesystem::path stateDir() {
    if (const auto xdgState = nonEmptyEnv("XDG_STATE_HOME")) { return std::filesystem::path(*xdgState) / "wisp"; }
    if (const auto home = nonEmptyEnv("HOME")) { return std::filesystem::path(*home) / ".local" / "state" / "wisp"; }
    return std::filesystem::temp_directory_path() / "wisp";
}

// Caller must hold a mutex
void openLogFile() {
    g_file.reset(); // closes any previous file
    g_file.emplace(g_path, std::ios::app);
    g_writable = g_file->is_open();

    struct stat st{};
    if (g_writable && stat(g_path.c_str(), &st) == 0) {
        g_dev = st.st_dev;
        g_ino = st.st_ino;
    }
}

// Caller must hold g_mutex. Reopens log if it was rotated or deleted
void reopenIfRotated() {
    struct stat st{};
    if (stat(g_path.c_str(), &st) == 0 && st.st_dev == g_dev && st.st_ino == g_ino) return;
    openLogFile();
}

void rotateIfOversized(const std::filesystem::path &path) {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) return;

    auto size = std::filesystem::file_size(path, ec);
    if (ec || size < kMaxLogFileBytes) return;

    std::filesystem::path oldPath = path;
    oldPath += ".old";
    std::filesystem::rename(path, oldPath, ec);
}

// Caller must hold g_mutex.
void ensureInitialized() {
    if (g_initialized) return;
    g_initialized = true;

    g_path = stateDir() / "wisp.log";

    std::error_code ec;
    std::filesystem::create_directories(g_path.parent_path(), ec);
    if (ec) {
        std::cerr << "wisp: could not create log directory " << g_path.parent_path() << ": " << ec.message() << "\n";
    }

    rotateIfOversized(g_path);

    openLogFile();

    if (!g_writable) { std::cerr << "wisp: could not open log file " << g_path << ", logging to terminal only\n"; }
}

std::string timestamp() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
    const std::time_t t = system_clock::to_time_t(now);

    std::tm tm{};
    localtime_r(&t, &tm);

    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setw(3) << std::setfill('0') << ms.count();
    return ss.str();
}

std::string_view levelLabel(Level level) {
    switch (level) {
        case Level::Debug: return "DEBUG";
        case Level::Info: return "INFO ";
        case Level::Warning: return "WARN ";
        case Level::Error: return "ERROR";
    }
    return "?????";
}

const char *levelColor(Level level) {
    switch (level) {
        case Level::Debug: return "\033[2m";    // dim
        case Level::Info: return "\033[36m";    // cyan
        case Level::Warning: return "\033[33m"; // yellow
        case Level::Error: return "\033[1;31m"; // bold red
    }
    return "";
}

// Same palette as levelColor(), keyed by the text label that write()
// puts in the file (e.g. "INFO ") instead of the Level enum, so it can
// be used to recolor lines read back out of the log file.
const char *colorForLabel(const std::string &label) {
    if (label == "DEBUG") return levelColor(Level::Debug);
    if (label == "INFO") return levelColor(Level::Info);
    if (label == "WARN") return levelColor(Level::Warning);
    if (label == "ERROR") return levelColor(Level::Error);
    return "";
}

struct Entry {
    Level level;
    std::string_view category; // empty means the default "wisp" tag
    std::string_view message;
};

void write(const Entry &entry) {
    const std::scoped_lock lock(g_mutex);
    ensureInitialized();
    reopenIfRotated();

    const std::string_view tag = entry.category.empty() ? std::string_view("wisp") : entry.category;

    std::string plainLine;
    plainLine.append("[").append(timestamp()).append("] [").append(levelLabel(entry.level));
    plainLine.append("] [").append(tag).append("] ").append(entry.message);

    if (g_writable && g_file.has_value()) {
        *g_file << plainLine << "\n";
        g_file->flush();
    }

    const Level level = entry.level;

    const char *color = levelColor(level);
    const char *reset = "\033[0m";
    const bool toStderr = (level == Level::Warning || level == Level::Error);
    std::ostream &out = toStderr ? std::cerr : std::cout;
    out << color << plainLine << reset << "\n";
}

} // namespace

void debug(const std::string &message) {
    write({Level::Debug, "", message});
}
void debug(const std::string &category, const std::string &message) {
    write({Level::Debug, category, message});
}

void info(const std::string &message) {
    write({Level::Info, "", message});
}
void info(const std::string &category, const std::string &message) {
    write({Level::Info, category, message});
}

void warning(const std::string &message) {
    write({Level::Warning, "", message});
}
void warning(const std::string &category, const std::string &message) {
    write({Level::Warning, category, message});
}

void error(const std::string &message) {
    write({Level::Error, "", message});
}
void error(const std::string &category, const std::string &message) {
    write({Level::Error, category, message});
}

std::string filePath() {
    std::scoped_lock lock(g_mutex);
    ensureInitialized();
    return g_path.string();
}

std::string colorizeLine(const std::string &line) {
    // Lines look like: "[2026-08-28 10:50:51.835] [INFO ] [wisp] message"
    // The level tag is the second bracketed field. Find it without
    // assuming exact spacing so tweaks to timestamp() don't break this.
    const auto firstClose = line.find(']');
    if (firstClose == std::string::npos) return line;

    const auto secondOpen = line.find('[', firstClose);
    if (secondOpen == std::string::npos) return line;

    const auto secondClose = line.find(']', secondOpen);
    if (secondClose == std::string::npos) return line;

    std::string label = line.substr(secondOpen + 1, secondClose - secondOpen - 1);
    // Trim padding spaces, e.g. "INFO " -> "INFO".
    const auto lastNonSpace = label.find_last_not_of(' ');
    if (lastNonSpace != std::string::npos) label.erase(lastNonSpace + 1);

    const char *color = colorForLabel(label);
    if (*color == '\0') return line;

    return std::string(color) + line + "\033[0m";
}

} // namespace wisp::log

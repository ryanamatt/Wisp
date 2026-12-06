// src/cli/logCommand.cpp

#include "cli/logCommand.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <unistd.h>
#include <vector>

#include "logging/log.hpp"

namespace wisp::cli {

namespace {

// Value of an environment variable, or nullopt if it is unset or empty.
std::optional<std::string> nonEmptyEnv(const char *name) {
    const char *value = std::getenv(name);
    if (value == nullptr || *value == '\0') return std::nullopt;
    return std::string(value);
}

// $XDG_STATE_HOME/wisp/wisp.log, falling back to ~/.local/state/wisp/wisp.log.
std::optional<std::filesystem::path> resolveLogPath() {
    if (const auto xdgState = nonEmptyEnv("XDG_STATE_HOME")) {
        return std::filesystem::path(*xdgState) / "wisp" / "wisp.log";
    }
    if (const auto home = nonEmptyEnv("HOME")) {
        return std::filesystem::path(*home) / ".local" / "state" / "wisp" / "wisp.log";
    }
    return std::nullopt;
}

int clearLog(const std::filesystem::path &logPath) {
    std::ofstream logFile(logPath, std::ios::trunc);
    if (!logFile) {
        std::cerr << "wisp: could not clear log file at " << logPath << ": " << std::strerror(errno) << "\n";
        return 1;
    }
    std::cout << "wisp: cleared log file\n";
    return 0;
}

int printLog(const std::filesystem::path &logPath, LogCommand logCommand, int logNum) {
    std::ifstream logFile(logPath);
    if (!logFile) {
        std::cerr << "wisp: could not open log file at " << logPath << ": " << std::strerror(errno) << "\n";
        return 1;
    }

    // Only colorize when writing straight to a terminal, so piping
    // `wisp log` into grep/less/a file doesn't get littered with
    // escape codes.
    const bool colorize = isatty(fileno(stdout)) != 0;

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(logFile, line)) { lines.push_back(line); }

    size_t start = 0;
    size_t end = lines.size();

    const size_t count = logNum < 0 ? 0 : static_cast<size_t>(logNum);
    if (logCommand == LogCommand::Head) {
        end = std::min(count, lines.size());
    } else if (logCommand == LogCommand::Tail && lines.size() > count) {
        start = lines.size() - count;
    }

    for (size_t i = start; i < end; ++i) {
        const std::string &l = lines[i];
        std::cout << (colorize ? wisp::log::colorizeLine(l) : l) << "\n";
    }

    return 0;
}

} // namespace

int runLogCommand(LogCommand logCommand, int logNum) {
    const std::optional<std::filesystem::path> logPath = resolveLogPath();
    if (!logPath) {
        std::cerr << "wisp: unable to determine home or state directory for log path\n";
        return 1;
    }

    if (logCommand == LogCommand::Clear) return clearLog(*logPath);
    return printLog(*logPath, logCommand, logNum);
}

} // namespace wisp::cli

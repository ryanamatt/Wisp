// src/cli/doctorCommand.cpp

#include "cli/doctorCommand.hpp"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>

namespace wisp::cli {

namespace {

struct Dependency {
    const char *binary;  // executable looked up on PATH
    const char *package; // Arch package that provides it
};

constexpr std::array<Dependency, 13> kRequired = {
    {
        {"Hyprland", "hyprland"},
        {"quickshell", "quickshell"},
        {"jq", "jq"},
        {"awww", "awww"},
        {"gcalcli", "gcalcli"},
        {"curl", "curl"},
        {"cava", "cava"},
        {"pipewire", "pipewire"},
        {"hyprsunset", "hyprsunset"},
        {"cliphist", "cliphist"},
        {"wl-copy", "wl-clipboard"},
        {"grim", "grim"},
        {"slurp", "slurp"},
    },
};

bool onPath(const std::string &binary) {
    const char *pathEnv = std::getenv("PATH");
    if (pathEnv == nullptr || *pathEnv == '\0') return false;

    std::istringstream dirs(pathEnv);
    std::string dir;
    while (std::getline(dirs, dir, ':')) {
        if (dir.empty()) dir = ".";
        const std::filesystem::path candidate = std::filesystem::path(dir) / binary;
        std::error_code ec;
        if (std::filesystem::is_regular_file(candidate, ec) && access(candidate.c_str(), X_OK) == 0) return true;
    }
    return false;
}

} // namespace

int runDoctorCommand() {
    // Only colorize when writing straight to a terminal.
    const bool color = isatty(fileno(stdout)) != 0;
    const char *okTag = color ? "\033[1;32m ok \033[0m" : " ok ";
    const char *missTag = color ? "\033[1;31mmiss\033[0m" : "miss";

    std::vector<std::string> missingPackages;

    for (const Dependency &dep : kRequired) {
        if (onPath(dep.binary)) {
            std::cout << "  " << okTag << " " << dep.binary << "\n";
        } else {
            std::cout << "  " << missTag << " " << dep.binary << " (package: " << dep.package << ")\n";
            missingPackages.emplace_back(dep.package);
        }
    }

    if (missingPackages.empty()) {
        std::cout << "\nwisp: all required dependencies are installed\n";
        return 0;
    }

    std::cout << "\nwisp: " << missingPackages.size() << " required dependenc"
              << (missingPackages.size() == 1 ? "y is" : "ies are") << " missing. Install with:\n"
              << "  yay -S --needed";
    for (const std::string &pkg : missingPackages) { std::cout << " " << pkg; }
    std::cout << "\n";
    return 1;
}

} // namespace wisp::cli

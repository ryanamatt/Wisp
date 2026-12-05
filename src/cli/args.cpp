// src/cli/args.cpp

#include "cli/args.hpp"

#include <array>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "config/config.hpp"
#include "version.hpp"

#ifndef WISP_DEFAULT_QML_DIR
#define WISP_DEFAULT_QML_DIR ""
#endif

namespace wisp::cli {

namespace {

std::string absolutePath(const std::string &p) {
    if (p.empty()) return p;
    std::error_code ec;
    auto abs = std::filesystem::absolute(p, ec);
    return ec ? p : abs.lexically_normal().string();
}

enum class Outcome : std::uint8_t {
    Unmatched, // not this handler's argument, try the next one
    Handled,   // consumed, keep parsing
    Stop,      // parsed.earlyExit is set, stop parsing
};

// Cursor over the arg list plus the result being built
struct ParsedState {
    ParsedArgs &parsed;
    const std::vector<std::string> &args;
    const char *argv0;
    size_t index = 0;

    [[nodiscard]] std::string current() const {
        return args[index];
    }
    [[nodiscard]] bool hasNext() const {
        return index + 1 < args.size();
    }
    const std::string &next() {
        return args[++index];
    }
};

Outcome stopWith(ParsedState &state, int exitCode) {
    state.parsed.earlyExit = exitCode;
    return Outcome::Stop;
}

Outcome fail(ParsedState &state, const std::string &message) {
    std::cerr << "wisp: " << message << "\n";
    return stopWith(state, 1);
}

struct PathOption {
    const char *flag;
    std::string ParsedArgs::*field;
    const char *kind; // used in the "requires a <kind> argument" error
};

constexpr std::array kPathOptions{
    PathOption{"-f", &ParsedArgs::qmlDir, "directory"},
    PathOption{"-c", &ParsedArgs::configPath, "file"},
    PathOption{"-C", &ParsedArgs::colorsPath, "file"},
    PathOption{"-m", &ParsedArgs::modulePath, "directory"},
};

struct NamedCommand {
    const char *name;
    Command command;
};

constexpr std::array kSimpleCommands{
    NamedCommand{"run", Command::Run},       NamedCommand{"kill", Command::Kill},
    NamedCommand{"reload", Command::Reload}, NamedCommand{"status", Command::Status},
    NamedCommand{"doctor", Command::Doctor}, NamedCommand{"targets", Command::Targets},
};

std::optional<LogCommand> logSubcommand(const std::string &name) {
    if (name == "head") return LogCommand::Head;
    if (name == "tail") return LogCommand::Tail;
    if (name == "clear") return LogCommand::Clear;
    return std::nullopt;
}

std::optional<int> parseCount(const std::string &text) {
    try {
        size_t consumed = 0;
        const int n = std::stoi(text, &consumed);
        if (consumed != text.size() || n < 0) return std::nullopt;
        return n;
    } catch (const std::exception &) { return std::nullopt; }
}

Outcome handleSimpleFlag(ParsedState &state) {
    const std::string &arg = state.current();
    if (arg == "-h" || arg == "--help") {
        printUsage(state.argv0);
        return stopWith(state, 0);
    }
    if (arg == "-v" || arg == "--version") {
        printVersion();
        return stopWith(state, 0);
    }
    if (arg == "-d" || arg == "--disown") {
        state.parsed.disown = true;
        return Outcome::Handled;
    }
    return Outcome::Unmatched;
}

Outcome handlePathOption(ParsedState &state) {
    const std::string &arg = state.current();
    for (const PathOption &option : kPathOptions) {
        if (arg != option.flag) continue;
        if (!state.hasNext()) return fail(state, arg + " requires a " + option.kind + " argument");
        state.parsed.*option.field = absolutePath(state.next());
        return Outcome::Handled;
    }
    return Outcome::Unmatched;
}

Outcome handleSimpleCommand(ParsedState &state) {
    const std::string &arg = state.current();
    for (const NamedCommand &entry : kSimpleCommands) {
        if (arg != entry.name) continue;
        state.parsed.command = entry.command;
        return Outcome::Handled;
    }
    return Outcome::Unmatched;
}

Outcome handleLog(ParsedState &state) {
    if (state.current() != "log") return Outcome::Unmatched;

    state.parsed.command = Command::Log;
    state.parsed.logCommand = LogCommand::Tail;
    if (!state.hasNext()) return Outcome::Handled;

    const std::string &logArg = state.next();
    const std::optional<LogCommand> sub = logSubcommand(logArg);
    if (!sub) return fail(state, "unknown log argument '" + logArg + "'");
    state.parsed.logCommand = *sub;
    if (!state.hasNext()) return Outcome::Handled;

    const std::string &countArg = state.next();
    const std::optional<int> count = parseCount(countArg);
    if (!count) return fail(state, "invalid number for log count '" + countArg + "'");
    state.parsed.logNum = *count;
    return Outcome::Handled;
}

Outcome handleIpc(ParsedState &state) {
    const std::string &arg = state.current();
    if (arg == "lock") {
        state.parsed.command = Command::Ipc;
        state.parsed.ipcTarget = "lock";
        state.parsed.ipcAction = "lock";
        return Outcome::Handled;
    }
    if (arg != "open" && arg != "close" && arg != "toggle") return Outcome::Unmatched;

    state.parsed.command = Command::Ipc;
    state.parsed.ipcAction = arg;
    if (!state.hasNext()) return fail(state, "'" + arg + "' requires a target, e.g. `wisp " + arg + " themeSwitcher`");
    state.parsed.ipcTarget = state.next();
    return Outcome::Handled;
}

using Handler = Outcome (*)(ParsedState &);

constexpr std::array kHandlers{
    Handler{handleSimpleFlag}, Handler{handlePathOption}, Handler{handleSimpleCommand},
    Handler{handleLog},        Handler{handleIpc},
};

Outcome handleArg(ParsedState &state) {
    for (const Handler handler : kHandlers) {
        const Outcome outcome = handler(state);
        if (outcome != Outcome::Unmatched) return outcome;
    }
    return Outcome::Unmatched;
}

} // namespace

void printUsage(const char *argv0) {
    std::cout << "Usage: " << argv0
              << " [command] [options]\n"
                 "\n"
                 "Commands:\n"
                 "  run                 Launch the bar\n"
                 "  kill                Stop a running wisp instance\n"
                 "  reload              Restart the quickshell process of a running wisp instance\n"
                 "  log [head|tail|clear] [n] Print or manage log contents (default: tail 15 lines)\n"
                 "  status              Shows the status of the Wisp Shell\n"
                 "  doctor              Check that all required dependencies are installed\n"
                 "  open <target>       Open a widget/popup, e.g. `wisp open themeSwitcher`\n"
                 "  close <target>      Close a widget/popup, e.g. `wisp close calendar`\n"
                 "  toggle <target>     Toggle a widget/popup, e.g. `wisp toggle themeSwitcher`\n"
                 "  targets             List the targets usable with open/close/toggle\n"
                 "  lock                Lock the screen\n"
                 "\n"
                 "Options:\n"
                 "  -d                  Disown: return control to the shell immediately\n"
                 "                      and keep running detached\n"
                 "  -f <dir>            Directory containing shell.qml\n"
                 "                      (default: "
              << WISP_DEFAULT_QML_DIR
              << ")\n"
                 "  -m <dir>            Extra QML module import path, checked before\n"
                 "                      the installed modules. Useful for testing an\n"
                 "                      unreleased build without installing it, e.g.\n"
                 "                      `-m build/qml` alongside `-f`.\n"
                 "  -c <file>           Path to config.json\n"
                 "                      (default: "
              << wisp::config::defaultPath()
              << ")\n"
                 "  -C <file>           Path to colors.json\n"
                 "                      (default: "
              << wisp::config::defaultColorsPath()
              << ")\n"
                 "  -h, --help          Show this help message\n"
                 "  -v, --version       Show version information\n";
}

void printVersion() {
    std::cout << "        .-.\n"
              << "     .-(   )-.\n"
              << "    (__  Wisp __)\n"
              << "       `-._.-'\n"
              << "\n"
              << "Version: " << WISP_VERSION << "\n"
              << "Built: " << WISP_BUILD_DATE << "\n"
              << "Commit: " << WISP_COMMIT_HASH << "\n"
              << "\n"
              << "Keep following the strange light\n";
}

ParsedArgs parse(int argc, char **argv) {
    ParsedArgs parsed;
    parsed.qmlDir = WISP_DEFAULT_QML_DIR;
    parsed.configPath = wisp::config::defaultPath();
    parsed.colorsPath = wisp::config::defaultColorsPath();

    std::vector<std::string> args(argv + 1, argv + argc);
    ParsedState state{parsed, args, argv[0]};

    for (; state.index < args.size(); ++state.index) {
        const Outcome outcome = handleArg(state);
        if (outcome == Outcome::Stop) return parsed;
        if (outcome == Outcome::Unmatched) {
            std::cerr << "wisp: unrecognized argument '" << state.current() << "'\n\n";
            printUsage(argv[0]);
            parsed.earlyExit = 1;
            return parsed;
        }
    }

    return parsed;
}

} // namespace wisp::cli

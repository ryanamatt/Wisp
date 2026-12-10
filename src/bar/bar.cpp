// src/bar/bar.cpp

#include "bar/bar.hpp"

#include <array>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <optional>
#include <poll.h>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "config/config.hpp"
#include "env.hpp"
#include "logging/log.hpp"
#include "process/pidfile.hpp"
#include "process/supervisor.hpp"

#ifndef WISP_QML_IMPORT_PATH
#define WISP_QML_IMPORT_PATH ""
#endif

#ifndef WISP_SHARE_DIR
#define WISP_SHARE_DIR ""
#endif

namespace wisp::bar {

namespace {

// Value of an environment variable, or nullopt if it is unset or empty.
std::optional<std::string> nonEmptyEnv(const char *name) {
    const char *value = std::getenv(name);
    if (value == nullptr || *value == '\0') return std::nullopt;
    return std::string(value);
}

// Removes ANSI escape sequences like "\033[32m" from a line.
std::string stripAnsi(const std::string &in) {
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '\033' && i + 1 < in.size() && in[i + 1] == '[') {
            i += 2;
            while (i < in.size() && (in[i] < '@' || in[i] > '~')) ++i; // skip to final byte
            continue;
        }
        out += in[i];
    }
    return out;
}

// Maps quickshell's own "  INFO: ..." style prefixes onto wisp log levels.
void emitQuickshellLine(const std::string &raw) {
    std::string line = stripAnsi(raw);

    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    const auto start = line.find_first_not_of(' ');
    if (start == std::string::npos) return; // blank line
    line.erase(0, start);

    struct Prefix {
        const char *text;
        void (*emit)(const std::string &, const std::string &);
    };
    static constexpr std::array prefixes{
        Prefix{"TRACE:", wisp::log::debug},  Prefix{"DEBUG:", wisp::log::debug}, Prefix{"INFO:", wisp::log::info},
        Prefix{"WARN:", wisp::log::warning}, Prefix{"ERROR:", wisp::log::error},
    };

    for (const auto &p : prefixes) {
        const std::string text = p.text;
        if (line.compare(0, text.size(), text) == 0) {
            line.erase(0, text.size());
            const auto s = line.find_first_not_of(' ');
            line.erase(0, s == std::string::npos ? line.size() : s);
            p.emit("quickshell", line);
            return;
        }
    }

    // No level prefix (e.g. qml console.log output).
    wisp::log::info("quickshell", line);
}

// Reads the child's combined stdout/stderr and forwards it line by line
// into the wisp log.
class OutputPump {
public:
    OutputPump() = default;
    OutputPump(const OutputPump &) = delete;
    OutputPump &operator=(const OutputPump &) = delete;

    ~OutputPump() { stopAndJoin(); }

    void start(int readFd) {
        fd_ = readFd;
        stop_ = false;

        // Block signals while creating the thread so it inherits a fully
        // blocked mask. Otherwise a SIGTERM/SIGHUP could be delivered to
        // this thread instead of the supervisor waiting in sigtimedwait().
        sigset_t all;
        sigset_t old;
        sigfillset(&all);
        pthread_sigmask(SIG_SETMASK, &all, &old);
        thread_ = std::thread([this] { run(); });
        pthread_sigmask(SIG_SETMASK, &old, nullptr);
    }

    // Call after the child has been reaped. Drains whatever is left, then
    // returns. Uses a flag instead of waiting for EOF because a process
    // quickshell spawned could still hold the pipe's write end open.
    void stopAndJoin() {
        stop_ = true;
        if (thread_.joinable()) thread_.join();
    }

private:
    void run() {
        std::string buf;
        std::array<char, 4096> chunk{};
        for (;;) {
            pollfd p{fd_, POLLIN, 0};
            int r = poll(&p, 1, 100);
            if (r < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (r == 0) {
                if (stop_) break; // nothing pending and the child is gone
                continue;
            }
            ssize_t n = read(fd_, chunk.data(), chunk.size());
            if (n < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (n == 0) break; // EOF
            buf.append(chunk.data(), static_cast<size_t>(n));

            size_t pos;
            while ((pos = buf.find('\n')) != std::string::npos) {
                emitQuickshellLine(buf.substr(0, pos));
                buf.erase(0, pos + 1);
            }
        }
        if (!buf.empty()) emitQuickshellLine(buf);
        close(fd_);
    }

    int fd_ = -1;
    std::atomic<bool> stop_{false};
    std::thread thread_;
};

// Signals the supervisor consumes synchronously with sigtimedwait() instead
// of through async handlers. Because they stay blocked, one that arrives
// between "check" and "wait" stays pending rather than being lost.
struct SupervisorSignals {
    sigset_t waitMask;     // blocked in the supervisor, consumed by sigtimedwait()
    sigset_t previousMask; // mask from before blocking; restored in the child and on exit
};

// Blocks the supervisor's signals in the calling thread. Threads created
// afterwards inherit the block; threads created earlier do not, which is
// one reason the handler flags are still checked in superviseChild().
SupervisorSignals blockSupervisorSignals() {
    SupervisorSignals sigs{};
    sigemptyset(&sigs.waitMask);
    for (const int sig : std::array{SIGTERM, SIGINT, SIGUSR1, SIGCHLD}) sigaddset(&sigs.waitMask, sig);
    pthread_sigmask(SIG_BLOCK, &sigs.waitMask, &sigs.previousMask);
    return sigs;
}

// Forks and execs quickshell for the given qmlDir. Returns the child's
// pid in the parent, and never returns in the child (it either execs
// or _exit(127)s on failure). Returns -1 if fork() itself failed.
// childMask is the signal mask quickshell should start with.
pid_t spawnQuickshell(const std::string &qmlDir, OutputPump &pump, const sigset_t &childMask) {
    std::array<int, 2> fds{};
    if (pipe2(fds.data(), O_CLOEXEC) != 0) {
        wisp::log::error(std::string("pipe failed: ") + std::strerror(errno));
        return -1;
    }

    // Log before forking. The child must not touch the logger's mutex.
    wisp::log::debug("exec: quickshell -c " + qmlDir);

    pid_t pid = fork();
    if (pid < 0) {
        wisp::log::error(std::string("fork failed: ") + std::strerror(errno));
        close(fds[0]);
        close(fds[1]);
        return -1;
    }

    if (pid == 0) {
        // Child: become quickshell.
        // Child: send stdout and stderr into the pipe. dup2 clears
        // O_CLOEXEC on the new descriptors, the originals close on exec.
        dup2(fds[1], STDOUT_FILENO);
        dup2(fds[1], STDERR_FILENO);

        // Blocked masks survive exec. Without this quickshell would start
        // with SIGTERM blocked and ignore `wisp kill`.
        sigprocmask(SIG_SETMASK, &childMask, nullptr);

        setenv("QS_NO_RELOAD_POPUP", "1", 1);
        setenv("QT_MESSAGE_PATTERN", "%{category}: %{message} (%{file}:%{line} %{function})", 1);
        setenv("QT_LOGGING_RULES", "qt.qpa.wayland.textinput.warning=false", 1);

        std::vector<char *> args;
        args.push_back(const_cast<char *>("quickshell"));
        args.push_back(const_cast<char *>("-c"));
        args.push_back(const_cast<char *>(qmlDir.c_str()));
        args.push_back(nullptr);

        execvp("quickshell", args.data());

        // Only reached if execvp itself failed.
        const char *msg = "ERROR: failed to launch quickshell\n";
        ssize_t ignored = write(STDERR_FILENO, msg, std::strlen(msg));
        (void)ignored;
        _exit(127);
    }

    close(fds[1]);
    pump.start(fds[0]);
    return pid;
}

// Waits for `pid` to exit, retrying if a signal interrupts the wait.
void reapChild(pid_t pid) {
    int status = 0;
    while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {}
}

// The four paths runBar() is given, bundled so the helpers below do not take
// several adjacent std::string parameters that could be swapped by mistake.
struct BarPaths {
    const std::string &qmlDir;
    const std::string &configPath;
    const std::string &modulePath;
    const std::string &colorsPath;
};

std::string orNone(const std::string &value) { return value.empty() ? "<none>" : value; }

// Returns false (after logging why) if the bar cannot be started.
bool checkPreconditions(const BarPaths &paths) {
    const std::filesystem::path shellQml = std::filesystem::path(paths.qmlDir) / "shell.qml";

    if (!std::filesystem::exists(shellQml)) {
        wisp::log::error("cannot find shell.qml under " + paths.qmlDir);
        return false;
    }

    if (const auto existing = wisp::process::findRunningWispPid()) {
        wisp::log::warning("an instance is already running (pid " + std::to_string(*existing) + ")");
        return false;
    }

    return true;
}

// Sets QML2_IMPORT_PATH for quickshell and returns the value it set.
//
// -m lets a dev point at their build tree's QML modules before
// installing, so it takes priority over both the installed
// location and whatever the caller's shell already set.
std::string exportQmlImportPath(const std::string &modulePath) {
    std::string importPath;
    if (!modulePath.empty()) {
        importPath += modulePath;
        importPath += ':';
        wisp::log::info("using extra QML module path " + modulePath);
    }
    importPath += WISP_QML_IMPORT_PATH;

    if (const auto existing = nonEmptyEnv("QML2_IMPORT_PATH")) {
        wisp::log::warning("QML2_IMPORT_PATH is set in the environment (" + *existing +
                           "); ignoring it for the installed module path to avoid shadowing " +
                           std::string(WISP_QML_IMPORT_PATH));
    }

    wisp::log::debug("setting QML2_IMPORT_PATH=" + importPath);
    setenv("QML2_IMPORT_PATH", importPath.c_str(), 1);
    return importPath;
}

// Makes sure the share dir variable is set, keeping a caller-provided value if
// there is one. Returns the value in effect.
std::string exportShareDir() {
    if (const auto existing = nonEmptyEnv(wisp::env::kShareDir)) {
        wisp::log::debug(std::string(wisp::env::kShareDir) + " already set in the environment (" + *existing +
                         "); leaving it as-is");
        return *existing;
    }

    wisp::log::debug(std::string("setting ") + wisp::env::kShareDir + "=" + WISP_SHARE_DIR);
    setenv(wisp::env::kShareDir, WISP_SHARE_DIR, 1);
    return WISP_SHARE_DIR;
}

void setupEnvironment(const BarPaths &paths) {
    if (!paths.colorsPath.empty()) {
        setenv(wisp::env::kColorsPath, paths.colorsPath.c_str(), 1);
        wisp::log::info("using colors file " + paths.colorsPath);
    }

    const std::string importPath = exportQmlImportPath(paths.modulePath);
    const std::string shareDir = exportShareDir();

    wisp::log::info("environment ready: QML2_IMPORT_PATH=" + importPath + " " + wisp::env::kShareDir + "=" + shareDir);
}

// Handles a reload request: re-reads the config and restarts quickshell.
// Returns the new child's pid, or -1 if it could not be respawned.
pid_t reloadBar(pid_t child, OutputPump &pump, const BarPaths &paths, const SupervisorSignals &sigs) {
    wisp::process::clearReloadSignal();
    wisp::log::info("reload requested, restarting quickshell");

    wisp::config::load(paths.configPath);
    wisp::log::info("reloaded config from " + paths.configPath);

    kill(child, SIGTERM);
    reapChild(child);
    pump.stopAndJoin();

    const pid_t newChild = spawnQuickshell(paths.qmlDir, pump, sigs.previousMask);
    if (newChild < 0) {
        wisp::log::error("failed to respawn quickshell during reload");
        return -1;
    }
    wisp::log::info("quickshell restarted (pid " + std::to_string(newChild) + ")");
    return newChild;
}

// Logs how quickshell exited on its own (crash, `Qt.quit()`, etc.) and
// returns the exit code wisp should use.
int reportChildExit(int status) {
    if (WIFEXITED(status)) {
        const int exitCode = WEXITSTATUS(status);
        if (exitCode == 0) {
            wisp::log::info("quickshell exited normally");
        } else {
            wisp::log::warning("quickshell exited with code " + std::to_string(exitCode));
        }
        return exitCode;
    }
    if (WIFSIGNALED(status)) {
        const int sig = WTERMSIG(status);
        wisp::log::warning("quickshell terminated by signal " + std::to_string(sig));
        return 128 + sig;
    }
    return 0;
}

// Stops quickshell in response to a stop request. Returns wisp's exit code.
int shutDown(pid_t child) {
    wisp::log::info("stop signal received, shutting down");
    kill(child, SIGTERM);
    reapChild(child);
    return 0;
}

// Supervises the running quickshell until it exits or wisp is told to stop.
// Returns wisp's exit code.
//
// The stop/reload/child-exit signals are blocked and consumed with
// sigtimedwait(), so there is no window between checking for a request and
// starting to wait in which one can be lost: a signal that arrives early
// simply stays pending until the next sigtimedwait() call.
int superviseChild(pid_t child, OutputPump &pump, const BarPaths &paths, const SupervisorSignals &sigs) {
    // Wakes the loop even if a SIGCHLD is somehow missed.
    static constexpr timespec kSafetyNet{0, 200'000'000};

    for (;;) {
        if (wisp::process::gotTermSignal()) return shutDown(child);
        if (wisp::process::gotReloadSignal()) {
            child = reloadBar(child, pump, paths, sigs);
            if (child < 0) return 1;
            continue;
        }

        int status = 0;
        const pid_t waited = waitpid(child, &status, WNOHANG);
        if (waited == child) {
            pump.stopAndJoin();
            // There's nothing left to supervise, so wisp exits too.
            return reportChildExit(status);
        }
        if (waited == -1 && errno != EINTR) {
            wisp::log::error(std::string("waitpid failed: ") + std::strerror(errno));
            return 0;
        }

        // Returns the signal number, or -1 on timeout (EAGAIN) or when an
        // unblocked signal's handler ran (EINTR). Either way, loop back.
        switch (sigtimedwait(&sigs.waitMask, nullptr, &kSafetyNet)) {
            case SIGTERM:
            case SIGINT: return shutDown(child);
            case SIGUSR1:
                child = reloadBar(child, pump, paths, sigs);
                if (child < 0) return 1;
                break;
            default: // SIGCHLD, timeout, EINTR: re-check the child above
                break;
        }
    }
}

} // namespace

// Runs the bar by launching quickshell as a supervised child process.
// The wisp process itself stays alive (and named "wisp") for the
// lifetime of the bar, which is what lets `pgrep wisp`, `wisp kill`,
// and `wisp reload` find and control it.
int runBar(const std::string &qmlDir, const std::string &configPath, const std::string &modulePath,
           const std::string &colorsPath) {
    const BarPaths paths{qmlDir, configPath, modulePath, colorsPath};

    wisp::log::debug("runBar: qmlDir=" + qmlDir + " configPath=" + configPath + " modulePath=" + orNone(modulePath) +
                     " colorsPath=" + orNone(colorsPath));

    if (!checkPreconditions(paths)) return 1;

    wisp::config::load(configPath);
    wisp::log::info("loaded config from " + configPath);

    setupEnvironment(paths);

    wisp::process::installSupervisorSignalHandlers();
    // Block before writing the pid file, so `wisp kill` and `wisp reload`
    // cannot find this process before it is ready to wait for them.
    const SupervisorSignals sigs = blockSupervisorSignals();
    wisp::process::writePidFile(getpid());

    OutputPump pump;
    const pid_t child = spawnQuickshell(qmlDir, pump, sigs.previousMask);
    if (child < 0) {
        wisp::log::error("failed to start the bar");
        wisp::process::removePidFileIfOwnedBySelf();
        pthread_sigmask(SIG_SETMASK, &sigs.previousMask, nullptr);
        return 1;
    }

    wisp::log::info("bar started (quickshell pid " + std::to_string(child) + ")");

    const int exitCode = superviseChild(child, pump, paths, sigs);

    wisp::process::removePidFileIfOwnedBySelf();
    pthread_sigmask(SIG_SETMASK, &sigs.previousMask, nullptr);
    wisp::log::info("bar stopped");
    return exitCode;
}

} // namespace wisp::bar

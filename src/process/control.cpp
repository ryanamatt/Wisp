// src/process/control.cpp

#include "process/control.hpp"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstring>
#include <iostream>
#include <thread>
#include <unistd.h>

#include "process/pidfile.hpp"

namespace wisp::process {

namespace {

// Polls until `pid` no longer exists or `timeoutMs` elapses
bool waitForExit(pid_t pid, std::chrono::milliseconds timeout) {
    using namespace std::chrono_literals;
    constexpr auto pollInterval = 50ms;

    for (auto waited = 0ms; waited < timeout; waited += pollInterval) {
        if (kill(pid, 0) != 0 && errno == ESRCH) { return true; }
        std::this_thread::sleep_for(pollInterval);
    }
    return false;
}

} // namespace

int killInstance() {
    auto pid = wisp::process::findRunningWispPid();
    if (!pid) {
        std::cerr << "wisp: no running instance found\n";
        return 1;
    }

    if (kill(*pid, SIGTERM) != 0) {
        std::cerr << "wisp: failed to signal pid " << *pid << ": " << std::strerror(errno) << "\n";
        return 1;
    }

    using namespace std::chrono_literals;
    if (!waitForExit(*pid, 5000ms)) {
        std::cerr << "wisp: pid " << *pid << " did not exit within 5 seconds \n";
        return 1;
    }

    std::cout << "wisp: stopped running instance (pid " << *pid << ")\n";
    return 0;
}

int reloadInstance() {
    auto pid = wisp::process::findRunningWispPid();
    if (!pid) {
        std::cerr << "wisp: no running instance found\n";
        return 1;
    }

    if (kill(*pid, SIGUSR1) != 0) {
        std::cerr << "wisp: failed to signal pid " << *pid << ": " << std::strerror(errno) << "\n";
        return 1;
    }

    std::cout << "wisp: reloading running instance (pid " << *pid << ")\n";
    return 0;
}

} // namespace wisp::process

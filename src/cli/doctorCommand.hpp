// src/cli/doctorCommand.hpp

#pragma once

// The `wisp doctor` command: checks that every required runtime
// dependency is installed and reachable on PATH.
namespace wisp::cli {

// Returns 0 if every required dependency is found, 1 otherwise.
int runDoctorCommand();

} // namespace wisp::cli

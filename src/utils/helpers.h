/// @file
/// @brief Shell capture helper (capture_command_stdout) and recursive
///        directory creation helper (mkdir_p).
#pragma once
#include <optional>
#include <string>

/// Runs @p cmd in a shell and returns its trimmed stdout output.
/// Returns nullopt if popen fails, the command exits non-zero, or capture
/// fails.
std::optional<std::string> capture_command_stdout(const std::string& cmd);

/// Recursively creates @p dir and any missing parent directories (like mkdir
/// -p). Returns true on success or if @p dir already exists; false on failure.
bool mkdir_p(const std::string& dir);

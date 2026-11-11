/// @file
/// @brief CLI11 subcommand registrations for the `command` group
///        (list, get, remove).
#pragma once
#include <CLI11.hpp>
#include "../utils/database.h"

/// Registers the `get` subcommand (alias `show`) under @p app.
/// Requires one positional argument `symbol`.
/// Prints symbol, description, and expression; exits 1 if not found.
void cli_add_command_get(CLI::App& app, Database& db);

/// Registers the `list` subcommand (aliases `ls`, `dump`) under @p app.
/// Output format: `-f/--format` accepts table (default), csv, json, yaml;
/// shortcut flags `-C`, `-J`, `-Y` override `-f`.
/// `-o/--output` redirects stdout to a file; exits 1 if the file cannot be
/// opened.
void cli_add_command_list(CLI::App& app, Database& db);

/// Registers the `remove` subcommand (aliases `del`, `delete`, `rm`) under
/// @p app. Requires one positional argument `symbol`.
/// Exits 1 if the symbol is not found; prints a confirmation on success.
void cli_add_command_remove(CLI::App& app, Database& db);

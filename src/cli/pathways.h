/// @file
/// @brief CLI11 subcommand registrations for the `pathway` group
///        (set, get, list, remove).
#pragma once
#include <CLI11.hpp>
#include "../utils/database.h"

/// Registers the `set` subcommand under @p app.
///
/// Accepts three input forms:
///   - Positional symbol + `-d/--description` and/or `-x/--expression` flags
///   - Compact positional: `<symbol>:<desc>=<expr>` or
///   `<symbol>:"<desc>"=<expr>`
///   - Explicit `-s/--symbol`, `-d/--description`, `-x/--expression` flags
///
/// If both description and expression are supplied, performs an upsert.
/// If only one is supplied, updates that field on an existing row; exits 1 if
/// the row does not exist. Throws if neither -d nor -x is present.
void cli_add_pathway_set(CLI::App& app, Database& db);

/// Registers the `get` subcommand (alias `show`) under @p app.
/// Requires one positional argument `symbol`.
/// By default prints the expanded value; `-r/--raw` shows the stored
/// unexpanded expression. `-x/--expanded` takes precedence over `-r`.
/// Exits 1 if the symbol is not found.
void cli_add_pathway_get(CLI::App& app, Database& db);

/// Registers the `list` subcommand (alias `ls`) under @p app.
/// Output format: `-f/--format` accepts table (default), csv, json, yaml;
/// shortcut flags `-J`, `-C`, `-Y` override `-f`.
/// `-r/--raw` shows stored unexpanded expressions; `-x/--expanded` overrides
/// `-r`. `-o/--output` redirects stdout to a file; exits 1 on open failure.
void cli_add_pathway_list(CLI::App& app, Database& db);

/// Registers the `remove` subcommand (aliases `del`, `delete`, `rm`, `unset`)
/// under @p app. Requires one positional argument `symbol`.
/// Exits 1 if the entry is not found; prints a confirmation on success.
void cli_add_pathway_remove(CLI::App& app, Database& db);

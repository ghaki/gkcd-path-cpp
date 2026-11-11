/// @file
/// @brief CLI11 subcommand registration for `calculate` (alias `calc`).
#pragma once
#include <CLI11.hpp>

#include "../utils/database.h"

/// Registers the `calculate` subcommand (alias `calc`) under @p app.
/// Requires one positional argument `expression`.
/// Delegates resolution to resolve_expression(); if resolution returns nullopt,
/// falls back to collapse_slashes(expand_dots(expression)).
/// Unlike gkcd-path-expand, does not verify that the resolved path exists.
void cli_add_expand(CLI::App& app, Database& db);

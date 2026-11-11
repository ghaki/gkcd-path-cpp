/// @file
/// @brief Path expression utilities: expand, expand_dots, collapse_slashes,
///        resolve_expression, and git_toplevel.
#pragma once
#include <optional>
#include <string>

#include "./database.h"

/// Runs the command stored under the "git:top" alias and returns its output.
/// Returns nullopt if the alias is missing or the command fails
/// (e.g. not in a git repo).
std::optional<std::string> git_toplevel(Database& db);

/// Expands tokens in @p s using the database and process environment:
///   - `^`        → current git repository root (via git_toplevel)
///   - `$VAR`     → environment variable lookup
///   - `${VAR}`   → environment variable lookup (brace form)
///   - `%{alias}` → command stored in the commands table (via run_db_command)
/// Unknown or failing tokens are left in place or dropped silently; expansion
/// never aborts. Does not recursively expand substitution results.
std::string expand(const std::string& s, Database& db);

/// Converts runs of 3+ consecutive dots to an equivalent ../.. chain.
///
///   - "..."  → "../.."
///   - "...." → "../../.."
///   - etc
///
/// Single "." and ".." are passed through unchanged.
/// Operates purely on the string; does not access the filesystem or database.
std::string expand_dots(const std::string& s);

/// Collapses runs of consecutive '/' into a single '/'.
/// A leading "//" is preserved (UNC/special paths); all others are collapsed.
std::string collapse_slashes(const std::string& s);

/// Resolves a path expression to an absolute path product.
///
/// Applies expand_dots first, then resolves the first path component:
///   - '/' prefix → returned as-is
///   - '-'        → $OLDPWD; returns nullopt if unset
///   - '~'        → $HOME; returns nullopt if unset
///   - '^'        → git repository root; returns nullopt if unavailable
///   - otherwise  → stat check for an existing directory, then
///                  db_pathway_find + expand; returns nullopt if not found
///
/// Any trailing subpath is appended and duplicate slashes are collapsed.
/// Used by gkcd-path-expand (strict: exits on nullopt) and
/// gkcd-path-manage calculate (lenient: falls back to dot-expanded input).
std::optional<std::string> resolve_expression(const std::string& expression,
                                              Database& db);

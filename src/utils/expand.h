#pragma once
#include <optional>
#include <string>

#include "./database.h"

// Run the command stored under the "git:top" alias and return its output.
// Returns nullopt if the alias is missing or the command fails.
std::optional<std::string> git_toplevel(Database& db);

// Expand $VAR / ${VAR} from env, %{alias} from the commands table,
// and ^ to the current git repository root.
// Unknown or failing tokens are left unexpanded.
std::string expand(const std::string& s, Database& db);

// Convert runs of 3+ dots to the equivalent ../.. chain.
// "..." -> "../..", "...." -> "../../..", etc.  "." and ".." are left alone.
std::string expand_dots(const std::string& s);

// Collapse runs of consecutive '/' into a single '/'.
// A leading "//" is preserved (UNC/special paths); all others are collapsed.
std::string collapse_slashes(const std::string& s);

#pragma once
#include <string>

#include "./database.h"

// Expand $VAR / ${VAR} from env and %{alias} from the commands table.
// Unknown or failing tokens are left unexpanded.
std::string expand(const std::string& s, Database& db);

// Convert runs of 3+ dots to the equivalent ../.. chain.
// "..." -> "../..", "...." -> "../../..", etc.  "." and ".." are left alone.
std::string expand_dots(const std::string& s);

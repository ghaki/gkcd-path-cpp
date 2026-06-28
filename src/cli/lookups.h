#pragma once
#include <CLI11.hpp>
#include "../utils/database.h"

void cli_add_lookups_set(CLI::App& app, Database& db);
void cli_add_lookups_get(CLI::App& app, Database& db);
void cli_add_lookups_list(CLI::App& app, Database& db);
void cli_add_lookups_remove(CLI::App& app, Database& db);

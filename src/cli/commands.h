#pragma once
#include <CLI11.hpp>
#include "../utils/database.h"

void cli_add_command_get(CLI::App& app, Database& db);
void cli_add_command_list(CLI::App& app, Database& db);
void cli_add_command_remove(CLI::App& app, Database& db);

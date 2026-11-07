#pragma once
#include <CLI11.hpp>
#include "../utils/database.h"

void cli_add_pathway_set(CLI::App& app, Database& db);
void cli_add_pathway_get(CLI::App& app, Database& db);
void cli_add_pathway_list(CLI::App& app, Database& db);
void cli_add_pathway_remove(CLI::App& app, Database& db);

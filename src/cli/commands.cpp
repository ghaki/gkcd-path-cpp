/// @file
/// @brief CLI11 subcommand registrations for the `command` group
///        (list, get, remove).
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>

#include "../utils/dumps.h"
#include "./commands.h"

namespace {

/// One row from the `commands` table.
struct CommandRow {
  std::string symbol;       ///< Short identifier used to invoke the command.
  std::string description;  ///< Human-readable label.
  std::string expression;   ///< The shell command expression.
};

/// Fetches all rows from the `commands` table, ordered by symbol.
std::vector<CommandRow> fetch_all(Database& db) {
  const char* sql =
      "SELECT symbol, description, expression FROM commands ORDER BY symbol;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
    throw std::runtime_error(std::string("prepare: ") +
                             sqlite3_errmsg(db.handle()));
  std::vector<CommandRow> rows;
  while (sqlite3_step(stmt) == SQLITE_ROW) {
    auto col = [&](int i) -> std::string {
      const auto* t = sqlite3_column_text(stmt, i);
      return t ? reinterpret_cast<const char*>(t) : "";  // GCOV_EXCL_BR_LINE
    };
    rows.push_back({col(0), col(1), col(2)});
  }
  sqlite3_finalize(stmt);
  return rows;
}

/// Fetches all command rows and prints them in @p format (table, csv, json,
/// yaml).
void do_command_list(Database& db, const std::string& format) {
  auto src = fetch_all(db);
  std::vector<DumpRow> rows;
  rows.reserve(src.size());
  for (const auto& r : src)
    rows.push_back({r.symbol, r.description, r.expression});
  if (format == "csv")
    dump_csv(rows, "commands");
  else if (format == "json")
    dump_json(rows, "commands");
  else if (format == "yaml")
    dump_yaml(rows, "commands");
  else
    dump_table(rows, "COMMAND EXPRESSION", "(no commands)");
}

/// Prints symbol, description, and expression for @p symbol.
/// Exits 1 if the symbol is not found.
void do_command_get(Database& db, const std::string& symbol) {
  const char* sql =
      "SELECT symbol, description, expression FROM commands WHERE symbol = ?;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
    throw std::runtime_error(std::string("prepare: ") +
                             sqlite3_errmsg(db.handle()));

  sqlite3_bind_text(stmt, 1, symbol.c_str(), -1, SQLITE_TRANSIENT);

  if (sqlite3_step(stmt) == SQLITE_ROW) {
    auto col = [&](int i) -> std::string {
      const auto* t = sqlite3_column_text(stmt, i);
      return t ? reinterpret_cast<const char*>(t) : "";  // GCOV_EXCL_BR_LINE
    };
    std::printf("symbol:      %s\n", col(0).c_str());
    std::printf("description: %s\n", col(1).c_str());
    std::printf("expression:  %s\n", col(2).c_str());
  } else {  // GCOV_EXCL_START
    spdlog::error("No command found for '{}'", symbol);
    sqlite3_finalize(stmt);
    std::exit(1);
  }  // GCOV_EXCL_STOP
  sqlite3_finalize(stmt);
}

/// Deletes the row for @p symbol from `commands`.
/// Exits 1 if the symbol is not found; prints a confirmation on success.
void do_command_remove(Database& db, const std::string& symbol) {
  db.exec_params("DELETE FROM commands WHERE symbol = ?;", {symbol.c_str()});
  if (sqlite3_changes(db.handle()) == 0) {  // GCOV_EXCL_START
    spdlog::error("No command found for '{}'", symbol);
    std::exit(1);
  }  // GCOV_EXCL_STOP
  std::printf("Removed command '%s'\n", symbol.c_str());
}

}  // namespace

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------

void cli_add_command_list(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("list", "List all command expansions");
  cmd->alias("ls");
  cmd->alias("dump");

  /// Captured CLI option values for the `list` subcommand.
  struct ListState {
    std::string format = "table", output;
    bool csv = false, json = false, yaml = false;
  };
  auto state = std::make_shared<ListState>();

  cmd->add_option("-f,--format", state->format,
                  "Output format: table, csv, json, yaml")
      ->transform(CLI::ignore_case)
      ->check(CLI::IsMember({"table", "csv", "json", "yaml"}, CLI::ignore_case))
      ->default_val("table");
  cmd->add_flag("-C", state->csv, "Output as CSV (shortcut for -f csv)");
  cmd->add_flag("-J", state->json, "Output as JSON (shortcut for -f json)");
  cmd->add_flag("-Y", state->yaml, "Output as YAML (shortcut for -f yaml)");
  cmd->add_option("-o,--output", state->output, "Write output to file");

  cmd->callback([&db, state] {
    if (state->csv)
      state->format = "csv";
    else if (state->json)
      state->format = "json";
    else if (state->yaml)
      state->format = "yaml";
    if (!state->output.empty() &&
        !freopen(state->output.c_str(), "w", stdout)) {
      spdlog::error("Cannot open '{}' for writing",
                    state->output);  // GCOV_EXCL_LINE
      std::exit(1);                  // GCOV_EXCL_LINE
    }
    do_command_list(db, state->format);
  });
}

void cli_add_command_get(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("get", "Get an expansion command");
  cmd->alias("show");
  auto symbol = std::make_shared<std::string>();
  cmd->add_option("symbol", *symbol, "Command symbol")->required();
  cmd->callback([&db, symbol] { do_command_get(db, *symbol); });
}

void cli_add_command_remove(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("remove", "Remove an expansion command");
  cmd->alias("del");
  cmd->alias("delete");
  cmd->alias("rm");
  auto symbol = std::make_shared<std::string>();
  cmd->add_option("symbol", *symbol, "Command symbol")->required();
  cmd->callback([&db, symbol] { do_command_remove(db, *symbol); });
}

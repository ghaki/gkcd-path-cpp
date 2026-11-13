/// @file
/// @brief CLI11 subcommand registrations for the `pathway` group
///        (set, get, list, remove) and the compact-form parser.
#include <spdlog/spdlog.h>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "../utils/expand.h"
#include "../utils/format.h"
#include "./pathways.h"

namespace {

// ---------------------------------------------------------------------------
// set helpers
// ---------------------------------------------------------------------------

/// One row from the `path_lookups` table.
struct PathwayRow {
  std::string symbol;      ///< Short identifier for the pathway.
  std::string description; ///< Human-readable label.
  std::string expression;  ///< Stored (unexpanded) path expression.
};

/// Strips surrounding double-quotes from @p s if present; returns @p s as-is otherwise.
std::string strip_quotes(const std::string& s) {
  if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
    return s.substr(1, s.size() - 2);
  return s;
}

/// Parses the compact `set` form: `<symbol>:<desc>=<expr>` or
/// `<symbol>:"<desc>"=<expr>`. Returns nullopt if the string doesn't match.
std::optional<PathwayRow> parse_compact(const std::string& arg) {
  auto colon = arg.find(':');
  if (colon == std::string::npos || colon == 0)
    return std::nullopt;

  std::string symbol = arg.substr(0, colon);
  std::string rest = arg.substr(colon + 1);
  std::string description, expression;
  size_t i = 0;

  if (!rest.empty() && rest[i] == '"') {
    auto close = rest.find('"', 1);
    if (close == std::string::npos)
      return std::nullopt;
    description = rest.substr(1, close - 1);
    i = close + 1;
    if (i >= rest.size() || rest[i] != '=')
      return std::nullopt;
    ++i;
  } else {
    auto eq = rest.find('=');
    if (eq == std::string::npos)
      return std::nullopt;
    description = rest.substr(0, eq);
    i = eq + 1;
  }

  expression = strip_quotes(rest.substr(i));
  if (symbol.empty() || description.empty() || expression.empty())
    return std::nullopt;
  return PathwayRow{symbol, description, expression};
}

/// Executes the upsert/update logic for `pathway set`.
/// If @p compact is non-empty it is parsed first; otherwise @p symbol,
/// @p description, and @p expression are used directly.
/// Both description and expression → upsert. One field only → update (exits 1
/// if the row is missing). Neither → throws.
void cli_do_pathway_set(Database& db,
                        const std::string& compact,
                        const std::string& symbol,
                        const std::string& description,
                        const std::string& expression) {
  std::string symb_value = symbol;
  std::string desc_value = description;
  std::string expr_value = expression;

  if (!compact.empty()) {
    auto form = parse_compact(compact);
    if (!form)
      throw std::runtime_error("could not parse compact form: " + compact);
    symb_value = form->symbol;
    desc_value = form->description;
    expr_value = form->expression;
  }

  if (symb_value.empty())
    throw std::runtime_error("symbol is required");

  bool have_desc = !desc_value.empty();
  bool have_expr = !expr_value.empty();

  if (have_desc && have_expr) {
    db.exec_params(
        "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
        "?, ?)"
        " ON CONFLICT(symbol) DO UPDATE SET"
        "   description = excluded.description,"
        "   expression  = excluded.expression;",
        {symb_value.c_str(), desc_value.c_str(), expr_value.c_str()});
  } else if (have_desc) {
    db.exec_params("UPDATE path_lookups SET description = ? WHERE symbol = ?;",
                   {desc_value.c_str(), symb_value.c_str()});
    if (sqlite3_changes(db.handle()) == 0) {  // GCOV_EXCL_START
      spdlog::error("No entry found for '{}'", symb_value);
      std::exit(1);
    }  // GCOV_EXCL_STOP
  } else if (have_expr) {
    db.exec_params("UPDATE path_lookups SET expression = ? WHERE symbol = ?;",
                   {expr_value.c_str(), symb_value.c_str()});
    if (sqlite3_changes(db.handle()) == 0) {  // GCOV_EXCL_START
      spdlog::error("No entry found for '{}'", symb_value);
      std::exit(1);
    }  // GCOV_EXCL_STOP
  } else {
    throw std::runtime_error("at least one of -d or -x is required");
  }

  spdlog::info("Set '{}'", symb_value);
}

// ---------------------------------------------------------------------------
// get
// ---------------------------------------------------------------------------

/// Prints symbol, description, and expression for @p symbol.
/// If @p raw is false the expression is passed through expand() first.
/// Exits 1 if the symbol is not found.
void cli_do_pathway_get(Database& db, const std::string& symbol, bool raw) {
  const char* sql =
      "SELECT symbol, description, expression FROM path_lookups WHERE symbol = "
      "?;";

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
    std::string expression = col(2);
    std::printf("symbol:      %s\n", col(0).c_str());
    std::printf("description: %s\n", col(1).c_str());
    std::printf("expression:  %s\n",
                raw ? expression.c_str() : expand(expression, db).c_str());
  } else {  // GCOV_EXCL_START
    spdlog::error("No entry found for '{}'", symbol);
    sqlite3_finalize(stmt);
    std::exit(1);
  }  // GCOV_EXCL_STOP

  sqlite3_finalize(stmt);
}

// ---------------------------------------------------------------------------
// list helpers
// ---------------------------------------------------------------------------

/// Fetches all rows from the `path_lookups` table, ordered by symbol.
std::vector<PathwayRow> fetch_all(Database& db) {
  const char* sql =
      "SELECT symbol, description, expression FROM path_lookups ORDER BY "
      "symbol;";

  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
    throw std::runtime_error(std::string("prepare: ") +
                             sqlite3_errmsg(db.handle()));

  std::vector<PathwayRow> rows;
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

/// Prints @p rows as an ASCII table. Expands expressions unless @p raw is true.
void print_table(const std::vector<PathwayRow>& rows, bool raw, Database& db) {
  std::printf("%-20s  %-30s  %s\n", "SYMBOL", "DESCRIPTION",
              "PATHWAY EXPRESSION");
  std::printf("%-20s  %-30s  %s\n", "------", "-----------",
              "------------------");
  if (rows.empty()) {
    std::puts("(no entries)");
    return;
  }
  for (const auto& r : rows) {
    std::string product = raw ? r.expression : expand(r.expression, db);
    std::printf("%-20s  %-30s  %s\n", r.symbol.c_str(), r.description.c_str(),
                product.c_str());
  }
}

/// Prints @p rows as CSV (symbol,description,expression header + data rows).
void print_csv(const std::vector<PathwayRow>& rows, bool raw, Database& db) {
  std::puts("symbol,description,expression");
  for (const auto& r : rows) {
    std::string product = raw ? r.expression : expand(r.expression, db);
    std::printf("%s,%s,%s\n", csv_quote(r.symbol).c_str(),
                csv_quote(r.description).c_str(), csv_quote(product).c_str());
  }
}

/// Prints @p rows as a JSON array of objects with symbol, description, and expression keys.
void print_json(const std::vector<PathwayRow>& rows, bool raw, Database& db) {
  std::puts("[");
  for (size_t i = 0; i < rows.size(); ++i) {
    const auto& r = rows[i];
    std::string product = raw ? r.expression : expand(r.expression, db);
    std::printf(
        "  "
        "{\"symbol\":\"%s\",\"description\":\"%s\",\"expression\":\"%s\"}%s\n",
        json_escape(r.symbol).c_str(), json_escape(r.description).c_str(),
        json_escape(product).c_str(), i + 1 < rows.size() ? "," : "");
  }
  std::puts("]");
}

/// Prints @p rows as a YAML sequence of mappings with symbol, description, and expression keys.
void print_yaml(const std::vector<PathwayRow>& rows, bool raw, Database& db) {
  for (const auto& r : rows) {
    std::string product = raw ? r.expression : expand(r.expression, db);
    std::printf(
        "- symbol: \"%s\"\n  description: \"%s\"\n  expression: \"%s\"\n",
        yaml_escape(r.symbol).c_str(), yaml_escape(r.description).c_str(),
        yaml_escape(product).c_str());
  }
}

/// Fetches all pathway rows and prints them in @p format (table, csv, json, yaml).
/// Expands expressions unless @p raw is true.
void cli_do_pathway_list(Database& db, const std::string& format, bool raw) {
  auto rows = fetch_all(db);
  if (format == "csv")
    print_csv(rows, raw, db);
  else if (format == "json")
    print_json(rows, raw, db);
  else if (format == "yaml")
    print_yaml(rows, raw, db);
  else
    print_table(rows, raw, db);
}

// ---------------------------------------------------------------------------
// remove
// ---------------------------------------------------------------------------

/// Deletes the row for @p symbol from `path_lookups`.
/// Exits 1 if the symbol is not found; prints a confirmation on success.
void cli_do_pathway_remove(Database& db, const std::string& symbol) {
  db.exec_params("DELETE FROM path_lookups WHERE symbol = ?;",
                 {symbol.c_str()});
  if (sqlite3_changes(db.handle()) == 0) {  // GCOV_EXCL_START
    spdlog::error("No entry found for '{}'", symbol);
    std::exit(1);
  }  // GCOV_EXCL_STOP
  std::printf("Removed '%s'\n", symbol.c_str());
}

}  // namespace

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------

void cli_add_pathway_set(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("set", "Create or update a Path Expansion");

  /// Captured CLI option values for the `set` subcommand.
  struct SetState {
    std::string first_pos, compact, symbol, description, expression;
  };
  auto state = std::make_shared<SetState>();

  cmd->add_option("symbol_or_compact", state->first_pos,
                  "Path symbol OR compact form <symbol>=<expression>");
  cmd->add_option("-s,--symbol", state->symbol, "Path Symbol");
  cmd->add_option("-d,--description", state->description, "Path Description");
  cmd->add_option("-x,--expression", state->expression, "Path Expression");

  cmd->callback([&db, state] {
    if (!state->first_pos.empty()) {
      if (state->first_pos.find(':') != std::string::npos)
        state->compact = state->first_pos;
      else if (!state->symbol.empty())
        throw std::runtime_error("symbol specified twice: positional '" +
                                 state->first_pos + "' and -s '" +
                                 state->symbol + "'");
      else
        state->symbol = state->first_pos;
    }
    cli_do_pathway_set(db, state->compact, state->symbol, state->description,
                       state->expression);
  });
}

void cli_add_pathway_get(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("get", "Get a path lookup by symbol");
  cmd->alias("show");

  /// Captured CLI option values for the `get` subcommand.
  struct GetState {
    std::string symbol;
    bool raw = false, expanded = false;
  };
  auto state = std::make_shared<GetState>();

  cmd->add_option("symbol", state->symbol, "Path symbol")->required();
  cmd->add_flag("-r,--raw", state->raw, "Show unexpanded Path Expression");
  cmd->add_flag("-x,--expanded", state->expanded,
                "Show expanded Path Product    (default)");

  cmd->callback([&db, state] {
    bool raw = state->raw && !state->expanded;
    cli_do_pathway_get(db, state->symbol, raw);
  });
}

void cli_add_pathway_list(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("list", "List all Pathway Expansions");
  cmd->alias("ls");

  /// Captured CLI option values for the `list` subcommand.
  struct ListState {
    std::string format = "table", output;
    bool json = false, csv = false, yaml = false, raw = false, expanded = false;
  };
  auto state = std::make_shared<ListState>();

  cmd->add_option("-f,--format", state->format,
                  "Output format: table, csv, json, yaml")
      ->transform(CLI::ignore_case)
      ->check(CLI::IsMember({"table", "csv", "json", "yaml"}, CLI::ignore_case))
      ->default_val("table");
  cmd->add_flag("-J", state->json, "Output as JSON (shortcut for -f json)");
  cmd->add_flag("-C", state->csv, "Output as CSV (shortcut for -f csv)");
  cmd->add_flag("-Y", state->yaml, "Output as YAML (shortcut for -f yaml)");
  cmd->add_flag("-r,--raw", state->raw,
                "Show raw (unexpanded) Path Expressions");
  cmd->add_flag("-x,--expanded", state->expanded,
                "Show expanded Path Products    (default)");
  cmd->add_option("-o,--output", state->output, "Write output to file");

  cmd->callback([&db, state] {
    if (state->json)
      state->format = "json";
    else if (state->csv)
      state->format = "csv";
    else if (state->yaml)
      state->format = "yaml";
    bool raw = state->raw && !state->expanded;
    if (!state->output.empty() &&
        !freopen(state->output.c_str(), "w", stdout)) {
      spdlog::error("Cannot open '{}' for writing", state->output);  // GCOV_EXCL_LINE
      std::exit(1);  // GCOV_EXCL_LINE
    }
    cli_do_pathway_list(db, state->format, raw);
  });
}

void cli_add_pathway_remove(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand("remove", "Remove a Path Expansion");
  cmd->alias("del");
  cmd->alias("delete");
  cmd->alias("rm");
  cmd->alias("unset");
  auto symbol = std::make_shared<std::string>();

  cmd->add_option("symbol", *symbol, "Path symbol")->required();
  cmd->callback([&db, symbol] { cli_do_pathway_remove(db, *symbol); });
}

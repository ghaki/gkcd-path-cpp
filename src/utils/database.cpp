/// @file
/// @brief Database RAII wrapper and free-function helpers (db_file_path,
///        db_pathway_find, db_command_find, run_db_command).
#include <sys/stat.h>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>

#include <sqlite3.h>

#include "./database.h"
#include "./helpers.h"

Database::Database(const std::string& path, bool read_only) {
  if (read_only) {
    int rc = sqlite3_open_v2(path.c_str(), &db_, SQLITE_OPEN_READONLY, nullptr);
    if (rc != SQLITE_OK) {
      std::string msg = db_ ? sqlite3_errmsg(db_) : "unable to open database";
      sqlite3_close(db_);
      db_ = nullptr;
      if (rc == SQLITE_CANTOPEN) {
        // File does not exist; use an empty in-memory database so passthrough
        // expressions (absolute paths, ~, -) still work and all symbol lookups
        // return nullopt cleanly.
        sqlite3_open(":memory:", &db_);
        return;
      }
      throw std::runtime_error("sqlite3_open: " + msg);
    }
    int schema_version = -1;
    sqlite3_stmt* s = nullptr;
    if (sqlite3_prepare_v2(
            db_, "SELECT value FROM _meta WHERE key = 'schema_version';",
            -1, &s, nullptr) == SQLITE_OK) {
      if (sqlite3_step(s) == SQLITE_ROW) {
        const auto* v = sqlite3_column_text(s, 0);
        if (v)  // GCOV_EXCL_BR_LINE
          schema_version = std::atoi(reinterpret_cast<const char*>(v));
      }
      sqlite3_finalize(s);
    }
    if (schema_version != GKCD_SCHEMA_VERSION) {
      sqlite3_close(db_);
      db_ = nullptr;
      std::string detail = (schema_version < 0)
          ? "database is not initialized"
          : "database schema version " + std::to_string(schema_version) +
                " is not current";
      throw DatabaseSchemaError(detail +
                                "; run gkcd-path-manage to initialize or upgrade");
    }
    return;
  }

  if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
    std::string msg = sqlite3_errmsg(db_);
    sqlite3_close(db_);
    throw std::runtime_error("sqlite3_open: " + msg);
  }
  exec(
      "CREATE TABLE IF NOT EXISTS path_lookups ("
      "  id          INTEGER PRIMARY KEY,"
      "  symbol      TEXT NOT NULL UNIQUE,"
      "  description TEXT NOT NULL,"
      "  expression  TEXT NOT NULL"
      ");");
  exec(
      "CREATE TABLE IF NOT EXISTS commands ("
      "  id          INTEGER PRIMARY KEY,"
      "  symbol      TEXT NOT NULL UNIQUE,"
      "  description TEXT NOT NULL DEFAULT '',"
      "  expression  TEXT NOT NULL"
      ");");
  exec(
      "CREATE TABLE IF NOT EXISTS _meta ("
      "  key   TEXT NOT NULL UNIQUE,"
      "  value TEXT NOT NULL"
      ");");

  // Read schema version; absent means 0 (database predates versioning).
  int schema_version = 0;
  {
    sqlite3_stmt* s = nullptr;
    if (sqlite3_prepare_v2(
            db_, "SELECT value FROM _meta WHERE key = 'schema_version';",
            -1, &s, nullptr) == SQLITE_OK) {
      if (sqlite3_step(s) == SQLITE_ROW) {
        const auto* v = sqlite3_column_text(s, 0);
        if (v)
          schema_version = std::atoi(reinterpret_cast<const char*>(v));
      }
      sqlite3_finalize(s);
    }
  }

  // Schema v1 is the initial schema; seed built-in commands on first open.
  if (schema_version < GKCD_SCHEMA_VERSION) {
    exec(
        "INSERT OR IGNORE INTO commands (symbol, expression)"
        " VALUES ('git:top', 'git rev-parse --show-toplevel');");
    exec("INSERT OR REPLACE INTO _meta (key, value) VALUES ('schema_version', '" +
         std::to_string(GKCD_SCHEMA_VERSION) + "');");
  }
}


Database::~Database() {
  sqlite3_close(db_);
}

void Database::exec(const std::string& sql) {
  char* errmsg = nullptr;
  if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errmsg) != SQLITE_OK) {
    std::string msg = errmsg;
    sqlite3_free(errmsg);
    throw std::runtime_error("sqlite3_exec: " + msg);
  }
}

void Database::exec_params(const std::string& sql,
                           std::initializer_list<const char*> params) {
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
    throw std::runtime_error(std::string("prepare: ") + sqlite3_errmsg(db_));
  }
  int idx = 1;
  for (const char* p : params) {
    sqlite3_bind_text(stmt, idx++, p, -1, SQLITE_TRANSIENT);
  }
  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  if (rc != SQLITE_DONE) {
    throw std::runtime_error(std::string("exec: ") + sqlite3_errmsg(db_));
  }
}

std::string db_file_path() {
  std::string path;
  if (const char* val = std::getenv("GKCD_DATABASE")) {
    path = val;
  } else {
    const char* home = std::getenv("HOME");
    path = std::string(home ? home : ".") + "/.local/state/gkcd-paths.db";
  }

  auto slash = path.rfind('/');
  if (slash != std::string::npos) {
    std::string dir = path.substr(0, slash);
    if (!mkdir_p(dir))
      throw std::runtime_error("cannot create directory: " + dir);
  }
  return path;
}

std::optional<std::string> db_command_find(Database& db,
                                           const std::string& symbol) {
  const char* sql = "SELECT expression FROM commands WHERE symbol = ?;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return std::nullopt;
  }

  sqlite3_bind_text(stmt, 1, symbol.c_str(), -1, SQLITE_TRANSIENT);

  std::optional<std::string> result;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    const auto* text = sqlite3_column_text(stmt, 0);
    if (text)  // GCOV_EXCL_BR_LINE
      result = reinterpret_cast<const char*>(text);
  }

  sqlite3_finalize(stmt);
  return result;
}

std::optional<std::string> run_db_command(Database& db,
                                          const std::string& symbol) {
  std::optional<std::string> cmd = db_command_find(db, symbol);
  if (!cmd)
    return std::nullopt;
  return capture_command_stdout(*cmd);
}

std::optional<std::string> db_pathway_find(Database& db,
                                           const std::string& symbol) {
  const char* sql = "SELECT expression FROM path_lookups WHERE symbol = ?;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return std::nullopt;
  }

  sqlite3_bind_text(stmt, 1, symbol.c_str(), -1, SQLITE_TRANSIENT);

  std::optional<std::string> result;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    const auto* text = sqlite3_column_text(stmt, 0);
    if (text)  // GCOV_EXCL_BR_LINE
      result = reinterpret_cast<const char*>(text);
  }

  sqlite3_finalize(stmt);
  return result;
}

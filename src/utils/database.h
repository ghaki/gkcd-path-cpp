/// @file
/// @brief Database RAII wrapper (Database class) and free-function helpers
///        for path and command lookup (db_file_path, db_pathway_find,
///        db_command_find, run_db_command).
#pragma once
#include <sqlite3.h>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>

/// Current database schema version; increment when the schema changes.
constexpr int GKCD_SCHEMA_VERSION = 1;

/// Thrown by Database(path, read_only=true) when the on-disk schema version
/// does not match GKCD_SCHEMA_VERSION.
struct DatabaseSchemaError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

/// Thin RAII wrapper around a SQLite database connection.
///
/// Owns a single sqlite3* handle. Non-copyable.
/// Constructor opens the database and bootstraps the schema and seed data.
/// Destructor closes the connection; no explicit close() call is needed.
/// All SQL errors surface as std::runtime_error; never calls std::exit.
class Database {
 public:
  /// Opens the database at @p path; throws std::runtime_error on failure.
  ///
  /// When @p read_only is false (the default): opens read-write, creates
  /// tables and seeds built-in data on first open.
  ///
  /// When @p read_only is true: opens read-only; throws DatabaseSchemaError
  /// if the schema version is absent or does not match GKCD_SCHEMA_VERSION.
  explicit Database(const std::string& path, bool read_only = false);

  /// Closes the SQLite connection via sqlite3_close.
  ~Database();

  Database(const Database&) = delete;
  Database& operator=(const Database&) = delete;

  /// Executes @p sql with no bound parameters.
  /// Throws std::runtime_error on any SQLite error.
  void exec(const std::string& sql);

  /// Prepares @p sql, binds @p params positionally (1-based), and steps once.
  /// Throws std::runtime_error if prepare or step fails, or if the statement
  /// returns a row (SQLITE_DONE is the only accepted terminal state).
  void exec_params(const std::string& sql,
                   std::initializer_list<const char*> params);

  /// Returns the raw sqlite3* handle for callers that prepare their own
  /// statements.
  sqlite3* handle() const { return db_; }

 private:
  sqlite3* db_ = nullptr;
};

/// Returns the database file path, creating its parent directory if needed.
/// Uses $GKCD_DATABASE if set; otherwise defaults to
/// $HOME/.local/state/gkcd-paths.db (falls back to ./ if $HOME is unset).
/// Throws std::runtime_error if the parent directory cannot be created.
std::string db_file_path();

/// Looks up a pathway expression by @p symbol in path_lookups.
/// Returns the raw (unexpanded) expression string, or nullopt if not found
/// or if the query fails to prepare.
std::optional<std::string> db_pathway_find(Database& db,
                                           const std::string& symbol);

/// Looks up a command expression string by @p symbol in commands.
/// Returns the raw command string (not yet executed), or nullopt if not found
/// or if the query fails to prepare.
std::optional<std::string> db_command_find(Database& db,
                                           const std::string& symbol);

/// Looks up and executes the command stored under @p symbol.
/// Returns the trimmed stdout of the command, or nullopt if the symbol is
/// missing, the command exits non-zero, or capture fails.
std::optional<std::string> run_db_command(Database& db,
                                          const std::string& symbol);

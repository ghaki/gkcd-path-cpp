# Database: Objects

## `Database` — `src/utils/database.h` / `src/utils/database.cpp`

- Owns a single `sqlite3*` handle; non-copyable (copy constructor and assignment deleted).
- Constructor opens the database and bootstraps the schema and seed data.
- Destructor closes the connection; no explicit `close()` call is needed.
- `handle()` exposes the raw `sqlite3*` for callers that need to prepare their own statements.
- All SQL errors surface as `std::runtime_error` exceptions; the class never calls `std::exit`.

---
# Database: Methods

## `Database::Database(const std::string& path)` — `src/utils/database.cpp`

- Opens the SQLite database at `path`; throws `std::runtime_error` on failure.
- Creates three tables on first open if they do not exist: `path_lookups`, `commands`, `_meta`.
- Seeds one built-in command (`git:top`) exactly once, detected via the `_meta.initialized` key.

## `Database::~Database()` — `src/utils/database.cpp`

- Closes the SQLite connection via `sqlite3_close`.

## `Database::exec(const std::string& sql)` — `src/utils/database.cpp`

- Executes a SQL statement with no bound parameters.
- Throws `std::runtime_error` on any SQLite error.

## `Database::exec_params(const std::string& sql, std::initializer_list<const char*> params)` — `src/utils/database.cpp`

- Prepares a parameterized SQL statement and binds each string in `params` positionally (1-based).
- Throws `std::runtime_error` if prepare or step fails.
- Expects the statement to terminate with `SQLITE_DONE`; a row result is treated as an error.

## `db_file_path()` — `src/utils/database.cpp`

- Returns the database file path.
- Uses `$GKCD_DATABASE` if set; otherwise defaults to `$HOME/.local/state/gkcd-paths.db`.
- Falls back to `./.local/state/gkcd-paths.db` if `$HOME` is unset.
- Always calls `mkdir_p` on the parent directory before returning, regardless of source; throws `std::runtime_error` if the directory cannot be created.

## `db_pathway_find(Database& db, const std::string& symbol)` — `src/utils/database.cpp`

- Looks up a path lookup by `symbol` in `path_lookups`.
- Returns `std::nullopt` if not found or if the query fails.
- Returns the raw (unexpanded) expression string on success.

## `db_command_find(Database& db, const std::string& symbol)` — `src/utils/database.cpp`

- Looks up a command expression string by `symbol` in `commands`.
- Returns `std::nullopt` if not found or if the query fails.
- Returns the raw command string (not yet executed) on success.

## `db_command_run(Database& db, const std::string& symbol)` — `src/utils/database.cpp`

- Calls `db_command_find` to look up the command expression, then shells out via `capture_command_stdout` and returns the trimmed output.
- Returns `std::nullopt` if the symbol is not found, the shell command exits non-zero, or capture fails.
- Declared in `src/utils/helpers.h`; `helpers.cpp` is linked by all three build targets.

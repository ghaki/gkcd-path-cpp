#include <cstdio>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>
#include <sys/stat.h>

#include <sqlite3.h>

static bool mkdir_p(const std::string& dir) {
    struct stat st;
    if (stat(dir.c_str(), &st) == 0)
        return true;
    auto slash = dir.rfind('/');
    if (slash != std::string::npos && slash > 0)
        if (!mkdir_p(dir.substr(0, slash)))
            return false;
    return mkdir(dir.c_str(), 0700) == 0;
}

#include "./database.h"

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        std::string msg = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("sqlite3_open: " + msg);
    }
    exec(
        "CREATE TABLE IF NOT EXISTS path_lookups ("
        "  id          INTEGER PRIMARY KEY,"
        "  abbr        TEXT NOT NULL UNIQUE,"
        "  description TEXT NOT NULL,"
        "  expansion   TEXT NOT NULL"
        ");"
    );
    exec(
        "CREATE TABLE IF NOT EXISTS commands ("
        "  id      INTEGER PRIMARY KEY,"
        "  alias   TEXT NOT NULL UNIQUE,"
        "  command TEXT NOT NULL"
        ");"
    );
    exec(
        "CREATE TABLE IF NOT EXISTS _meta ("
        "  key   TEXT NOT NULL UNIQUE,"
        "  value TEXT NOT NULL"
        ");"
    );
    // Seed built-in commands exactly once on first open.
    exec("INSERT OR IGNORE INTO _meta (key, value) VALUES ('initialized', '1');");
    if (sqlite3_changes(db_) > 0) {
        exec(
            "INSERT INTO commands (alias, command)"
            " VALUES ('git:top', 'git rev-parse --show-toplevel');"
        );
    }
}

Database::~Database() { sqlite3_close(db_); }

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
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("prepare: ") + sqlite3_errmsg(db_));
    int idx = 1;
    for (const char* p : params)
        sqlite3_bind_text(stmt, idx++, p, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE)
        throw std::runtime_error(std::string("exec: ") + sqlite3_errmsg(db_));
}

static std::optional<std::string> db_run_capture(const std::string& cmd) {
    std::string redirected = cmd + " 2>/dev/null";
    FILE* pipe = popen(redirected.c_str(), "r");
    if (!pipe) return std::nullopt;
    char buf[512];
    std::string out;
    while (fgets(buf, sizeof(buf), pipe))
        out += buf;
    int status = pclose(pipe);
    if (status != 0) return std::nullopt;
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r'))
        out.pop_back();
    return out;
}

std::string db_file_path() {
    std::string path;
    if (const char* val = std::getenv("GKCD_PATHS_DB"))
        path = val;
    else {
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

std::optional<std::string> db_run_command(Database& db, const std::string& alias) {
    const char* sql = "SELECT command FROM commands WHERE alias = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        return std::nullopt;
    sqlite3_bind_text(stmt, 1, alias.c_str(), -1, SQLITE_TRANSIENT);
    std::optional<std::string> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string cmd =
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        result = db_run_capture(cmd);
    }
    sqlite3_finalize(stmt);
    return result;
}

std::optional<std::string> db_find_lookup(Database& db, const std::string& name) {
    const char* sql = "SELECT expansion FROM path_lookups WHERE abbr = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        return std::nullopt;
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    std::optional<std::string> result;
    if (sqlite3_step(stmt) == SQLITE_ROW)
        result = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    sqlite3_finalize(stmt);
    return result;
}

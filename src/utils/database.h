#pragma once
#include <initializer_list>
#include <optional>
#include <string>
#include <sqlite3.h>


class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void exec(const std::string& sql);
    void exec_params(const std::string& sql, std::initializer_list<const char*> params);

    sqlite3* handle() const { return db_; }

private:
    sqlite3* db_ = nullptr;
};

std::string db_file_path();
std::optional<std::string> db_pathway_find(Database& db, const std::string& symbol);
std::optional<std::string> db_command_find(Database& db, const std::string& symbol);
std::optional<std::string> db_command_run(Database& db, const std::string& symbol);

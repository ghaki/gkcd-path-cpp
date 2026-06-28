#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>

#include "./commands.h"
#include "../utils/format.h"

namespace {

struct CmdRow { std::string alias, command; };

std::vector<CmdRow> fetch_all(Database& db) {
    const char* sql = "SELECT alias, command FROM commands ORDER BY alias;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("prepare: ") + sqlite3_errmsg(db.handle()));
    std::vector<CmdRow> rows;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        rows.push_back({
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)),
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)),
        });
    }
    sqlite3_finalize(stmt);
    return rows;
}

void print_table(const std::vector<CmdRow>& rows) {
    std::printf("%-20s  %s\n", "ALIAS", "COMMAND");
    std::printf("%-20s  %s\n", "-----", "-------");
    if (rows.empty()) { std::puts("(no commands)"); return; }
    for (const auto& r : rows)
        std::printf("%-20s  %s\n", r.alias.c_str(), r.command.c_str());
}

void print_csv(const std::vector<CmdRow>& rows) {
    std::puts("alias,command");
    for (const auto& r : rows)
        std::printf("%s,%s\n",
            csv_quote(r.alias).c_str(),
            csv_quote(r.command).c_str());
}

void print_json(const std::vector<CmdRow>& rows) {
    std::puts("[");
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        std::printf("  {\"alias\":\"%s\",\"command\":\"%s\"}%s\n",
            json_escape(r.alias).c_str(),
            json_escape(r.command).c_str(),
            i + 1 < rows.size() ? "," : "");
    }
    std::puts("]");
}

void print_yaml(const std::vector<CmdRow>& rows) {
    for (const auto& r : rows)
        std::printf("- alias: \"%s\"\n  command: \"%s\"\n",
            yaml_escape(r.alias).c_str(),
            yaml_escape(r.command).c_str());
}

void do_command_list(Database& db, const std::string& format) {
    auto rows = fetch_all(db);
    if      (format == "csv")  print_csv(rows);
    else if (format == "json") print_json(rows);
    else if (format == "yaml") print_yaml(rows);
    else                       print_table(rows);
}

void do_command_get(Database& db, const std::string& alias) {
    const char* sql = "SELECT alias, command FROM commands WHERE alias = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("prepare: ") + sqlite3_errmsg(db.handle()));

    sqlite3_bind_text(stmt, 1, alias.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        std::printf("alias:   %s\n", sqlite3_column_text(stmt, 0));
        std::printf("command: %s\n", sqlite3_column_text(stmt, 1));
    } else {
        spdlog::error("No command found for '{}'", alias);
        sqlite3_finalize(stmt);
        std::exit(1);
    }
    sqlite3_finalize(stmt);
}

void do_command_remove(Database& db, const std::string& alias) {
    db.exec_params("DELETE FROM commands WHERE alias = ?;", {alias.c_str()});
    if (sqlite3_changes(db.handle()) == 0) {
        spdlog::error("No command found for '{}'", alias);
        std::exit(1);
    }
    std::printf("Removed command '%s'\n", alias.c_str());
}

} // namespace

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------

void cli_add_commands_list(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("list", "List all expansion commands");
    cmd->alias("ls");
    cmd->alias("dump");

    struct ListState {
        std::string format = "table", output;
        bool csv = false, json = false, yaml = false;
    };
    auto state = std::make_shared<ListState>();

    cmd->add_option("-f,--format", state->format, "Output format: table, csv, json, yaml")
        ->transform(CLI::ignore_case)
        ->check(CLI::IsMember({"table", "csv", "json", "yaml"}, CLI::ignore_case))
        ->default_val("table");
    cmd->add_flag("-C", state->csv,  "Output as CSV (shortcut for -f csv)");
    cmd->add_flag("-J", state->json, "Output as JSON (shortcut for -f json)");
    cmd->add_flag("-Y", state->yaml, "Output as YAML (shortcut for -f yaml)");
    cmd->add_option("-o,--output", state->output, "Write output to file");

    cmd->callback([&db, state] {
        if      (state->csv)  state->format = "csv";
        else if (state->json) state->format = "json";
        else if (state->yaml) state->format = "yaml";
        if (!state->output.empty() && !freopen(state->output.c_str(), "w", stdout)) {
            spdlog::error("Cannot open '{}' for writing", state->output);
            std::exit(1);
        }
        do_command_list(db, state->format);
    });
}

void cli_add_commands_get(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("get", "Get an expansion command");
    cmd->alias("show");
    auto alias = std::make_shared<std::string>();
    cmd->add_option("alias", *alias, "Command alias")->required();
    cmd->callback([&db, alias] { do_command_get(db, *alias); });
}

void cli_add_commands_remove(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("remove", "Remove an expansion command");
    cmd->alias("del");
    cmd->alias("delete");
    cmd->alias("rm");
    auto alias = std::make_shared<std::string>();
    cmd->add_option("alias", *alias, "Command alias")->required();
    cmd->callback([&db, alias] { do_command_remove(db, *alias); });
}

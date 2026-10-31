#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <spdlog/spdlog.h>

#include "./lookups.h"
#include "../utils/expand.h"
#include "../utils/format.h"

namespace {

// ---------------------------------------------------------------------------
// set helpers
// ---------------------------------------------------------------------------

struct CompactFields {
    std::string abbr;
    std::string description;
    std::string expansion;
};

std::string strip_quotes(const std::string& s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
        return s.substr(1, s.size() - 2);
    return s;
}

std::optional<CompactFields> parse_compact(const std::string& arg) {
    auto colon = arg.find(':');
    if (colon == std::string::npos || colon == 0) return std::nullopt;

    std::string abbr = arg.substr(0, colon);
    std::string rest = arg.substr(colon + 1);
    std::string description, expansion;
    size_t i = 0;

    if (!rest.empty() && rest[i] == '"') {
        auto close = rest.find('"', 1);
        if (close == std::string::npos) return std::nullopt;
        description = rest.substr(1, close - 1);
        i = close + 1;
        if (i >= rest.size() || rest[i] != '=') return std::nullopt;
        ++i;
    } else {
        auto eq = rest.find('=');
        if (eq == std::string::npos) return std::nullopt;
        description = rest.substr(0, eq);
        i = eq + 1;
    }

    expansion = strip_quotes(rest.substr(i));
    if (abbr.empty() || description.empty() || expansion.empty()) return std::nullopt;
    return CompactFields{abbr, description, expansion};
}

void cli_do_lookups_set(Database& db,
            const std::string& compact,
            const std::string& name,
            const std::string& desc,
            const std::string& expansion) {
    std::string abbr       = name;
    std::string final_desc = desc;
    std::string final_exp  = expansion;

    if (!compact.empty()) {
        auto f = parse_compact(compact);
        if (!f) throw std::runtime_error("could not parse compact form: " + compact);
        abbr       = f->abbr;
        final_desc = f->description;
        final_exp  = f->expansion;
    }

    if (abbr.empty()) throw std::runtime_error("name is required");

    bool have_desc = !final_desc.empty();
    bool have_exp  = !final_exp.empty();

    if (have_desc && have_exp) {
        db.exec_params(
            "INSERT INTO path_lookups (abbr, description, expansion) VALUES (?, ?, ?)"
            " ON CONFLICT(abbr) DO UPDATE SET"
            "   description = excluded.description,"
            "   expansion   = excluded.expansion;",
            {abbr.c_str(), final_desc.c_str(), final_exp.c_str()});
    } else if (have_desc) {
        db.exec_params(
            "UPDATE path_lookups SET description = ? WHERE abbr = ?;",
            {final_desc.c_str(), abbr.c_str()});
        if (sqlite3_changes(db.handle()) == 0) {
            spdlog::error("No entry found for '{}'", abbr);
            std::exit(1);
        }
    } else if (have_exp) {
        db.exec_params(
            "UPDATE path_lookups SET expansion = ? WHERE abbr = ?;",
            {final_exp.c_str(), abbr.c_str()});
        if (sqlite3_changes(db.handle()) == 0) {
            spdlog::error("No entry found for '{}'", abbr);
            std::exit(1);
        }
    } else {
        throw std::runtime_error("at least one of -d or -x is required");
    }

    spdlog::info("Set '{}'", abbr);
}

// ---------------------------------------------------------------------------
// get
// ---------------------------------------------------------------------------

void cli_do_lookups_get(Database& db, const std::string& name, bool raw) {
    const char* sql =
        "SELECT abbr, description, expansion FROM path_lookups WHERE abbr = ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("prepare: ") + sqlite3_errmsg(db.handle()));

    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string expansion =
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        std::printf("abbr:        %s\n", sqlite3_column_text(stmt, 0));
        std::printf("description: %s\n", sqlite3_column_text(stmt, 1));
        std::printf("expansion:   %s\n",
            raw ? expansion.c_str() : expand(expansion, db).c_str());
    } else {
        spdlog::error("No entry found for '{}'", name);
        sqlite3_finalize(stmt);
        std::exit(1);
    }
    sqlite3_finalize(stmt);
}

// ---------------------------------------------------------------------------
// list helpers
// ---------------------------------------------------------------------------

struct Row { std::string abbr, description, expansion; };

std::vector<Row> fetch_all(Database& db) {
    const char* sql =
        "SELECT abbr, description, expansion FROM path_lookups ORDER BY abbr;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("prepare: ") + sqlite3_errmsg(db.handle()));

    std::vector<Row> rows;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        rows.push_back({
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)),
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)),
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)),
        });
    }
    sqlite3_finalize(stmt);
    return rows;
}

void print_table(const std::vector<Row>& rows, bool raw, Database& db) {
    std::printf("%-20s  %-30s  %s\n", "ABBR", "DESCRIPTION", "EXPANSION");
    std::printf("%-20s  %-30s  %s\n", "----", "-----------", "---------");
    if (rows.empty()) { std::puts("(no entries)"); return; }
    for (const auto& r : rows) {
        std::string exp = raw ? r.expansion : expand(r.expansion, db);
        std::printf("%-20s  %-30s  %s\n",
            r.abbr.c_str(), r.description.c_str(), exp.c_str());
    }
}

void print_csv(const std::vector<Row>& rows, bool raw, Database& db) {
    std::puts("abbr,description,expansion");
    for (const auto& r : rows) {
        std::string exp = raw ? r.expansion : expand(r.expansion, db);
        std::printf("%s,%s,%s\n",
            csv_quote(r.abbr).c_str(),
            csv_quote(r.description).c_str(),
            csv_quote(exp).c_str());
    }
}

void print_json(const std::vector<Row>& rows, bool raw, Database& db) {
    std::puts("[");
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        std::string exp = raw ? r.expansion : expand(r.expansion, db);
        std::printf("  {\"abbr\":\"%s\",\"description\":\"%s\",\"expansion\":\"%s\"}%s\n",
            json_escape(r.abbr).c_str(),
            json_escape(r.description).c_str(),
            json_escape(exp).c_str(),
            i + 1 < rows.size() ? "," : "");
    }
    std::puts("]");
}

void print_yaml(const std::vector<Row>& rows, bool raw, Database& db) {
    for (const auto& r : rows) {
        std::string exp = raw ? r.expansion : expand(r.expansion, db);
        std::printf("- abbr: \"%s\"\n  description: \"%s\"\n  expansion: \"%s\"\n",
            yaml_escape(r.abbr).c_str(),
            yaml_escape(r.description).c_str(),
            yaml_escape(exp).c_str());
    }
}

void cli_do_lookups_list(Database& db, const std::string& format, bool raw) {
    auto rows = fetch_all(db);
    if      (format == "csv")  print_csv(rows, raw, db);
    else if (format == "json") print_json(rows, raw, db);
    else if (format == "yaml") print_yaml(rows, raw, db);
    else                       print_table(rows, raw, db);
}

// ---------------------------------------------------------------------------
// remove
// ---------------------------------------------------------------------------

void cli_do_lookups_remove(Database& db, const std::string& name) {
    db.exec_params("DELETE FROM path_lookups WHERE abbr = ?;", {name.c_str()});
    if (sqlite3_changes(db.handle()) == 0) {
        spdlog::error("No entry found for '{}'", name);
        std::exit(1);
    }
    std::printf("Removed '%s'\n", name.c_str());
}

} // namespace

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------

void cli_add_lookups_set(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("set", "Create or update a path lookup");

    struct SetState { std::string first_pos, compact, name, desc, expansion; };
    auto state = std::make_shared<SetState>();

    cmd->add_option("name_or_compact", state->first_pos,
        "Bare name OR compact form <name>:<desc>=<exp>");
    cmd->add_option("-n,--name",        state->name,      "Abbreviation name");
    cmd->add_option("-d,--description", state->desc,      "Description");
    cmd->add_option("-x,--expansion",   state->expansion, "Path expansion");

    cmd->callback([&db, state] {
        if (!state->first_pos.empty()) {
            if (state->first_pos.find(':') != std::string::npos)
                state->compact = state->first_pos;
            else if (!state->name.empty())
                throw std::runtime_error("name specified twice: positional '" + state->first_pos + "' and -n '" + state->name + "'");
            else
                state->name = state->first_pos;
        }
        cli_do_lookups_set(db, state->compact, state->name, state->desc, state->expansion);
    });
}

void cli_add_lookups_get(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("get", "Get path expansion by name");
    cmd->alias("show");

    struct GetState { std::string name; bool raw = false, expanded = false; };
    auto state = std::make_shared<GetState>();

    cmd->add_option("name", state->name, "Abbreviation name")->required();
    cmd->add_flag("-r,--raw",      state->raw,      "Show raw unexpanded value");
    cmd->add_flag("-x,--expanded", state->expanded, "Show expanded value (default)");

    cmd->callback([&db, state] {
        bool raw = state->raw && !state->expanded;
        cli_do_lookups_get(db, state->name, raw);
    });
}

void cli_add_lookups_list(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("list", "List all path lookups");
    cmd->alias("ls");

    struct ListState {
        std::string format = "table", output;
        bool json = false, csv = false, yaml = false, raw = false, expanded = false;
    };
    auto state = std::make_shared<ListState>();

    cmd->add_option("-f,--format", state->format, "Output format: table, csv, json, yaml")
        ->transform(CLI::ignore_case)
        ->check(CLI::IsMember({"table", "csv", "json", "yaml"}, CLI::ignore_case))
        ->default_val("table");
    cmd->add_flag("-J", state->json, "Output as JSON (shortcut for -f json)");
    cmd->add_flag("-C", state->csv,  "Output as CSV (shortcut for -f csv)");
    cmd->add_flag("-Y", state->yaml, "Output as YAML (shortcut for -f yaml)");
    cmd->add_flag("-r,--raw",      state->raw,      "Show raw (unexpanded) values");
    cmd->add_flag("-x,--expanded", state->expanded, "Show expanded values (default)");
    cmd->add_option("-o,--output", state->output,   "Write output to file");

    cmd->callback([&db, state] {
        if      (state->json) state->format = "json";
        else if (state->csv)  state->format = "csv";
        else if (state->yaml) state->format = "yaml";
        bool raw = state->raw && !state->expanded;
        if (!state->output.empty() && !freopen(state->output.c_str(), "w", stdout)) {
            spdlog::error("Cannot open '{}' for writing", state->output);
            std::exit(1);
        }
        cli_do_lookups_list(db, state->format, raw);
    });
}

void cli_add_lookups_remove(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("remove", "Remove a path lookup");
    cmd->alias("del");
    cmd->alias("delete");
    cmd->alias("rm");
    cmd->alias("unset");
    auto name = std::make_shared<std::string>();

    cmd->add_option("name", *name, "Abbreviation name")->required();
    cmd->callback([&db, name] { cli_do_lookups_remove(db, *name); });
}

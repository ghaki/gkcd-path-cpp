#include <CLI11.hpp>
#include <cstdio>
#include <string>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include "cli/calculate.h"
#include "cli/commands.h"
#include "cli/lookups.h"
#include "utils/database.h"
#include "version.h"

int main(int argc, char* argv[]) {
    {
        const char* log_file = std::getenv("GKCD_LOG_FILE");
        if (log_file)
            spdlog::set_default_logger(spdlog::basic_logger_mt(GKCD_PATH_MGR_PROGRAM, log_file));
        else
            spdlog::set_default_logger(spdlog::stderr_color_mt(GKCD_PATH_MGR_PROGRAM));
        spdlog::set_pattern("%n [%l] %v");

        spdlog::level::level_enum level = spdlog::level::info;
        if (const char* lvl = std::getenv("LOG_LEVEL"))
            level = spdlog::level::from_str(lvl);
        spdlog::set_level(level);
    }

    try {
        Database db(db_file_path());

        CLI::App app{GKCD_PATH_MGR_DESCRIPTION};
        app.set_version_flag("-v,--version", std::string(GKCD_PATH_MGR_PROGRAM) + " " + GKCD_PATH_VERSION);
        app.require_subcommand(1);

        auto* ver_cmd = app.add_subcommand("version", "Print version");
        ver_cmd->callback([] {
            std::printf("%s %s\n", GKCD_PATH_MGR_PROGRAM, GKCD_PATH_VERSION);
        });

        // Register placeholder so "help" appears in the subcommand listing.
        // Callback is set after all subcommands are registered so the captured
        // text is complete.
        auto* help_cmd = app.add_subcommand("help", "Print help");

        auto* cli_lookups = app.add_subcommand("lookup", "Manage path lookups");
        cli_lookups->alias("path");
        cli_lookups->require_subcommand(1);
        cli_add_lookups_set(*cli_lookups, db);
        cli_add_lookups_get(*cli_lookups, db);
        cli_add_lookups_list(*cli_lookups, db);
        cli_add_lookups_remove(*cli_lookups, db);

        auto* cli_commands = app.add_subcommand("command", "Manage expansion commands");
        cli_commands->alias("cmd");
        cli_commands->require_subcommand(1);
        cli_add_commands_list(*cli_commands, db);
        cli_add_commands_get(*cli_commands, db);
        cli_add_commands_remove(*cli_commands, db);

        cli_add_calculate(app, db);

        std::string help_text = app.help();
        help_cmd->callback([help_text] {
            std::fputs(help_text.c_str(), stdout);
        });

        if (argc == 1) {
            std::fputs(app.help().c_str(), stderr);
            return 1;
        }

        CLI11_PARSE(app, argc, argv);
    } catch (const std::exception& e) {
        spdlog::error("{}", e.what());
        return 1;
    }
    return 0;
}

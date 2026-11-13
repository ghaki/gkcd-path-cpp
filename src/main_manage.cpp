/// @file
/// @brief Entry point for gkcd-path-manage: CLI dispatcher for the pathway,
///        command, calculate, version, and help subcommands.
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>
#include <CLI11.hpp>
#include <cstdio>
#include <string>

#include "cli/commands.h"
#include "cli/expand.h"
#include "cli/pathways.h"
#include "utils/database.h"
#include "version.h"

/// Entry point for the gkcd-path-manage binary.
/// Reads $GKCD_LOG_FILE to route spdlog output; falls back to stderr color
/// sink. Reads $GKCD_LOG_LEVEL then $LOG_LEVEL for the log level; defaults to
/// warn. Opens the database via db_file_path() and registers subcommands:
///   - calculate (alias calc): resolve a path expression
///   - pathway   (alias path): set, get, list, remove
///   - command   (aliases cmd, commands): list, get, remove
///   - version: print the app name and version string
///   - help: print the root-level CLI help to stdout
/// Prints help to stderr and exits 1 if invoked with no arguments.
/// Catches std::exception and logs via spdlog before exiting 1.
int main(int argc, char* argv[]) {  // GCOV_EXCL_START
  {
    const char* log_file = std::getenv("GKCD_LOG_FILE");
    if (log_file)
      spdlog::set_default_logger(
          spdlog::basic_logger_mt(GKCD_MANAGE_PROGRAM, log_file));
    else
      spdlog::set_default_logger(spdlog::stderr_color_mt(GKCD_MANAGE_PROGRAM));
    spdlog::set_pattern("%n [%l] %v");

    const char* level_str = std::getenv("GKCD_LOG_LEVEL");
    if (!level_str) {
      level_str = std::getenv("LOG_LEVEL");
    }

    spdlog::set_level(level_str ? spdlog::level::from_str(level_str)
                                : spdlog::level::warn);
  }

  try {
    Database db(db_file_path());

    CLI::App app{GKCD_MANAGE_DESCRIPTION};
    app.set_version_flag("-v,--version", std::string(GKCD_MANAGE_PROGRAM) +
                                             " " + GKCD_COMMON_VERSION);
    app.require_subcommand(1);

    auto* ver_cmd = app.add_subcommand("version", "Print version");
    ver_cmd->callback([] {
      std::printf("%s %s\n", GKCD_MANAGE_PROGRAM, GKCD_COMMON_VERSION);
    });

    // Register placeholder so "help" appears in the subcommand listing.
    // Callback is set after all subcommands are registered so the captured
    // text is complete.
    auto* help_cmd = app.add_subcommand("help", "Print help");

    auto* cli_pathway =
        app.add_subcommand("pathway", "Manage pathway expressions");
    cli_pathway->alias("path");
    cli_pathway->require_subcommand(1);

    cli_add_pathway_set(*cli_pathway, db);
    cli_add_pathway_get(*cli_pathway, db);
    cli_add_pathway_list(*cli_pathway, db);
    cli_add_pathway_remove(*cli_pathway, db);

    auto* cli_command =
        app.add_subcommand("command", "Manage command expressions");
    cli_command->alias("cmd");
    cli_command->alias("commands");
    cli_command->require_subcommand(1);

    cli_add_command_list(*cli_command, db);
    cli_add_command_get(*cli_command, db);
    cli_add_command_remove(*cli_command, db);

    cli_add_expand(app, db);

    std::string help_text = app.help();
    help_cmd->callback([help_text] { std::fputs(help_text.c_str(), stdout); });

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
}  // GCOV_EXCL_STOP

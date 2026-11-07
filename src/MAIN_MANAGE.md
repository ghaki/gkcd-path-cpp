# main_manage: Methods

The purpose of this program is to manage the GKCD database.

## `main(int argc, char* argv[])` — `src/main_manage.cpp`

- Entry point for the `gkcd-path-manage` binary.
- Reads `$GKCD_LOG_FILE` to route spdlog output; falls back to stderr color sink.
- Reads `$GKCD_LOG_LEVEL` then `$LOG_LEVEL` for the log level; defaults to `warn`.
- Opens the database via `db_file_path()` and registers all subcommands:
  - `calculate` (alias `calc`): expand a path expression (delegates to `cli_add_expand`)
  - `command` (aliases `cmd`, `commands`): `list`, `get`, `remove`
  - `pathway` (alias `path`): `set`, `get`, `list`, `remove`
  - `version`: prints the app name and version string
  - `help`: prints the standard CLI help to stdout and exits 0; the help text is captured from `app.help()` after all subcommands are registered but before `CLI11_PARSE` runs, so the callback holds the root-level text rather than the subcommand's own context
- Prints help to stderr and exits 1 if invoked with no arguments.
- Catches `std::exception` and logs the message via spdlog before exiting 1.
- Exposes `-v`/`--version` as top-level flags (distinct from the `version` subcommand).

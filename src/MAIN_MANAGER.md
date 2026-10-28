# main_manager: Methods

## `main(int argc, char* argv[])` — `src/main_manager.cpp`

- Entry point for the `gkcd-path-manager` binary.
- Configures spdlog to write warnings and above to stderr.
- Opens the database via `db_file_path()` and registers all subcommands:
  - `lookup` (alias `path`): `set`, `get`, `list`, `remove`
  - `command` (alias `cmd`): `list`, `get`, `remove`
  - `calculate` (alias `calc`)
  - `version`: prints the app name and version string
- Prints help to stderr and exits 1 if invoked with no arguments.
- Catches `std::exception` and logs the message via spdlog before exiting 1.
- Exposes `--version` as a top-level flag (distinct from the `version` subcommand).

# Commands: Objects

## `CmdRow` — `src/cli/commands.cpp` (anonymous namespace)

- Plain data struct holding one row from the `commands` table: `alias` and `command` strings.
- Used only inside `fetch_all` and the `print_*` helpers in `commands.cpp`.

## `ListState` (commands) — `src/cli/commands.cpp`

- Local state struct captured by the `cli_add_commands_list` callback lambda.
- Fields: `format` (default `"table"`), `output` (file path), and bool flags `csv`, `json`, `yaml`.
- Format shortcut flags override `format` at callback time; `output` redirects stdout when non-empty.

---

# Commands: Methods

## `cli_add_commands_get(CLI::App& app, Database& db)` — `src/cli/commands.cpp`

- Registers the `get` subcommand (alias `show`) under the `command` group.
- Requires one positional argument `alias`.
- Prints `alias` and `command` fields; exits 1 with an error if the alias is not found.

## `cli_add_commands_list(CLI::App& app, Database& db)` — `src/cli/commands.cpp`

- Registers the `list` subcommand (aliases `ls`, `dump`) under the `command` group.
- Output format controlled by `-f/--format` (`table`, `csv`, `json`, `yaml`; default `table`) or shortcut flags `-C`, `-J`, `-Y`.
- `-o/--output` redirects stdout to a file; exits 1 if the file cannot be opened.
- Format flags `-C`/`-J`/`-Y` override `-f` when set.

## `cli_add_commands_remove(CLI::App& app, Database& db)` — `src/cli/commands.cpp`

- Registers the `remove` subcommand (aliases `del`, `delete`, `rm`) under the `command` group.
- Requires one positional argument `alias`.
- Exits 1 with an error if the alias is not found; prints a confirmation message on success.

# Lookups: Objects

## `Row` — `src/cli/lookups.cpp` (anonymous namespace)

- Plain data struct holding one row from `path_lookups`: `abbr`, `description`, and `expansion` strings.
- Used only inside `fetch_all` and the `print_*` helpers in `lookups.cpp`.

## `CompactFields` — `src/cli/lookups.cpp` (anonymous namespace)

- Plain data struct produced by `parse_compact`: `abbr`, `description`, and `expansion` strings.
- Represents the decoded fields from a compact-form argument `<name>:<desc>=<exp>`.

## `SetState` — `src/cli/lookups.cpp`

- Local state struct captured by the `cli_add_lookups_set` callback lambda.
- Fields: `first_pos` (raw positional arg), `compact`, `name`, `desc`, `expansion`.
- `first_pos` is routed to either `compact` or `name` at callback time based on whether it contains `:`.

## `GetState` — `src/cli/lookups.cpp`

- Local state struct captured by the `cli_add_lookups_get` callback lambda.
- Fields: `name`, `raw` flag, `expanded` flag.
- `-x/--expanded` takes precedence over `-r/--raw`; both false means expanded (the default).

## `ListState` (lookups) — `src/cli/lookups.cpp`

- Local state struct captured by the `cli_add_lookups_list` callback lambda.
- Fields: `format` (default `"table"`), `output`, bool flags `json`, `csv`, `yaml`, `raw`, `expanded`.
- Format shortcut flags and raw/expanded flag resolution happen at callback time.

---

# Lookups: Methods

## `cli_add_lookups_set(CLI::App& app, Database& db)` — `src/cli/lookups.cpp`

- Registers the `set` subcommand under the `lookup` group.
- Accepts either a bare name (positional) plus `-d`/`-x` flags, or a compact form `<name>:<desc>=<exp>` (or `<name>:"<desc>"=<exp>`).
- A positional argument containing `:` is treated as the compact form; otherwise it sets the name.
- If both `--description` and `--expansion` are supplied, performs an upsert.
- If only one is supplied, updates that field on an existing row; exits 1 if the row does not exist.
- Requires at least one of `-d` or `-x`; throws if neither is present.

## `cli_add_lookups_get(CLI::App& app, Database& db)` — `src/cli/lookups.cpp`

- Registers the `get` subcommand (alias `show`) under the `lookup` group.
- Requires one positional argument `name`.
- By default prints the expanded value; `-r/--raw` shows the stored unexpanded string.
- `-x/--expanded` takes precedence over `-r` when both are passed.

## `cli_add_lookups_list(CLI::App& app, Database& db)` — `src/cli/lookups.cpp`

- Registers the `list` subcommand (alias `ls`) under the `lookup` group.
- Output format controlled by `-f/--format` or shortcut flags `-J`, `-C`, `-Y`.
- `-r/--raw` shows stored unexpanded values; `-x/--expanded` overrides `-r`.
- `-o/--output` redirects stdout to a file; exits 1 if the file cannot be opened.

## `cli_add_lookups_remove(CLI::App& app, Database& db)` — `src/cli/lookups.cpp`

- Registers the `remove` subcommand (aliases `del`, `delete`, `rm`, `unset`) under the `lookup` group.
- Requires one positional argument `name`.
- Exits 1 with an error if the entry is not found; prints a confirmation message on success.

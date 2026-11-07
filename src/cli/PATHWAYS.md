# Pathway: Objects

## `PathwayRow` — `src/cli/pathways.cpp` (anonymous namespace)

- Plain data struct holding one row from `path_lookups`: `symbol`, `description`, and `expression` strings.
- Used only inside `fetch_all` and the `print_*` helpers in `pathways.cpp`.

## `SetState` — `src/cli/pathways.cpp`

- Local state struct captured by the `cli_add_pathway_set` callback lambda.
- Fields: `first_pos` (raw positional arg), `compact`, `symbol`, `description`, `expression`.
- `first_pos` is routed to either `compact` or `symbol` at callback time based on whether it contains `:`.

## `GetState` — `src/cli/pathways.cpp`

- Local state struct captured by the `cli_add_pathway_get` callback lambda.
- Fields: `symbol`, `raw` flag, `expanded` flag.
- `-x/--expanded` takes precedence over `-r/--raw`; both false means expanded (the default).

## `ListState` (pathway) — `src/cli/pathways.cpp`

- Local state struct captured by the `cli_add_pathway_list` callback lambda.
- Fields: `format` (default `"table"`), `output`, bool flags `json`, `csv`, `yaml`, `raw`, `expanded`.
- Format shortcut flags and raw/expanded flag resolution happen at callback time.

---

# Pathway: Methods

## `cli_add_pathway_set(CLI::App& app, Database& db)` — `src/cli/pathways.cpp`

- Registers the `set` subcommand under the `pathway` group.
- Accepts either a bare symbol (positional) plus `-d`/`-x` flags, a compact positional containing `:` (`<symbol>:<desc>=<exp>` or `<symbol>:"<desc>"=<exp>`), or explicit `-s/--symbol`, `-d/--description`, `-x/--expression` flags.
- If both `--description` and `--expression` are supplied, performs an upsert.
- If only one is supplied, updates that field on an existing row; exits 1 if the row does not exist.
- Requires at least one of `-d` or `-x`; throws if neither is present.

## `cli_add_pathway_get(CLI::App& app, Database& db)` — `src/cli/pathways.cpp`

- Registers the `get` subcommand (alias `show`) under the `pathway` group.
- Requires one positional argument `symbol`.
- By default prints the expanded value; `-r/--raw` shows the stored unexpanded expression.
- `-x/--expanded` takes precedence over `-r` when both are passed.

## `cli_add_pathway_list(CLI::App& app, Database& db)` — `src/cli/pathways.cpp`

- Registers the `list` subcommand (alias `ls`) under the `pathway` group.
- Output format controlled by `-f/--format` or shortcut flags `-J`, `-C`, `-Y`.
- `-r/--raw` shows stored unexpanded expressions; `-x/--expanded` overrides `-r`.
- `-o/--output` redirects stdout to a file; exits 1 if the file cannot be opened.

## `cli_add_pathway_remove(CLI::App& app, Database& db)` — `src/cli/pathways.cpp`

- Registers the `remove` subcommand (aliases `del`, `delete`, `rm`, `unset`) under the `pathway` group.
- Requires one positional argument `symbol`.
- Exits 1 with an error if the entry is not found; prints a confirmation message on success.

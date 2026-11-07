# gkcd-path: Methods

The purpose of this script is to provide the `gkcd` shell function and its
helpers. Source it (or symlink `gkcd-path.zsh → gkcd-path.bash`) to make
`gkcd` available in the current shell. Requires `gkcd-path-expand` and
`gkcd-path-manage` to be on `PATH`.

## `gkcd_log(sev, ...)` — `scripts/gkcd-path.bash`

- Formats and writes a log line to stderr: `gkcd [SEV] <message>`.
- `sev` is uppercased via `${sev^^}`.

## `gkcd_usage([message])` — `scripts/gkcd-path.bash`

- Prints the `gkcd` usage text.
- Called with no arguments: writes to stdout and returns 0 (for `-h`/`--help`).
- Called with a message argument: writes to stderr, then logs `gkcd [ERROR] <message>`, and returns 1 (for error paths).

## `gkcd([options] [expression])` — `scripts/gkcd-path.bash`

- No arguments: behaves like `cd` (changes to `$HOME`) and prints `pwd`.
- `--help`: prints usage to stdout, exits 0.
- `--version`: delegates to `gkcd-path-expand --version`, exits with its status.
- `-C`: lists available command expansions via `gkcd-path-manage command ls`.
- `-D`: enables debug logging by exporting `LOG_LEVEL=debug`.
- `-E [args...]`: passes all remaining arguments directly to `gkcd-path-expand`.
- `-M [args...]`: passes all remaining arguments directly to `gkcd-path-manage`.
- `-P`: lists available path expansions via `gkcd-path-manage path ls`.
- `-h`: prints usage to stdout, exits 0.
- `-v`: delegates to `gkcd-path-expand --version`, exits with its status.
- `-x`: resolves the expression but does not `cd`; prints the expansion to stderr and `pwd` to stdout.
- Wrong argument count (not exactly one positional): calls `gkcd_usage` with an error, exits 1.
- Expansion failure: logs `gkcd [ERROR] <expression>: no such lookup or directory` to stderr, exits 1.
- `cd` failure: logs `gkcd [ERROR] <product>: failed to change directory` to stderr, prints `pwd`, exits 1.
- On success: prints `pwd` after changing directory.
- Uses `OPTIND=1` at entry so getopts is safe to call multiple times in the same shell session.

## `alias cw=gkcd` — `scripts/gkcd-path.bash`

- Convenience alias; active in interactive shells where alias expansion is enabled.

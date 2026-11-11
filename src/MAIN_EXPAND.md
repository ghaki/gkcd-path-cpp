# main_expand: Methods

The purpose of this program is to mutate a user supplied path
with alias and dot expansions.

## `version(FILE* out)` — `src/main_expand.cpp`

- Prints `<app-name> <version>` to `out`.

## `usage(FILE* out)` — `src/main_expand.cpp`

- Prints `GKCD_EXPAND_DESCRIPTION`, then the usage/help message, to `out` (stdout for `-h`/`--help`, stderr for bad invocation).

## `main(int argc, char* argv[])` — `src/main_expand.cpp`

- Entry point for the `gkcd-expand` binary; expects exactly one argument.
- `-h`/`--help`: prints usage to stdout, exits 0.
- `-v`/`--version`: prints version to stdout, exits 0.
- Any other wrong argument count: prints usage to stderr, exits 1.
- Delegates resolution to `resolve_expression()` from `src/utils/expand.cpp`.
  Returns 1 (no output) if resolution returns `nullopt`.
- Verifies the resolved path is an accessible directory via `stat`; exits 1 if not.
- Prints the resolved path to stdout on success; all exceptions are caught and exit 1 silently.

## `resolve_expression(expression, db)` — `src/utils/expand.cpp`

- Shared resolution logic used by both `gkcd-path-expand` (strict: exits on failure)
  and `gkcd-path-manage calculate` (lenient: falls back to dot-expanded input).
- Applies `expand_dots` first.
- Resolution order:
  1. If expression starts with `/`, return it as-is.
  2. If the first component is `-`, use `$OLDPWD`; returns `nullopt` if unset.
  3. If the first component is `~`, use `$HOME`; returns `nullopt` if unset.
  4. If the first component is `^`, execute the `git:top` command to get the repository root; returns `nullopt` if it fails.
  5. If the full path names an existing directory on disk, return it as-is.
  6. Otherwise look up the first component in `path_lookups`; returns `nullopt` if not found.
- Appends any trailing subpath and collapses duplicate slashes via `collapse_slashes`.

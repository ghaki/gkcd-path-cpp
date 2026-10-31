# main_calculate: Methods

The purpose of this program is to mutate a user supplied path
with alias and dot expansions.

## `version(FILE* out)` — `src/main_calculate.cpp`

- Prints `<app-name> <version>` to `out`.

## `usage(FILE* out)` — `src/main_calculate.cpp`

- Prints `GKCD_PATH_CALC_DESCRIPTION`, then the usage/help message, to `out` (stdout for `-h`/`--help`, stderr for bad invocation).

## `main(int argc, char* argv[])` — `src/main_calculate.cpp`

- Entry point for the `gk-path-calc` binary; expects exactly one argument.
- `-h`/`--help`: prints usage to stdout, exits 0.
- `-v`/`--version`: prints version to stdout, exits 0.
- Any other wrong argument count: prints usage to stderr, exits 1.
- Resolution order:
  1. If expression starts with `/`, use it as-is.
  2. If the first component is `-`, use `$OLDPWD`; exits 1 if unset.
  3. If the first component is `~`, use `$HOME`; exits 1 if unset.
  4. If the first component is `^`, execute the `git:top` command to get the repository root; exits 1 if it fails.
  5. If the full path is a directory on disk, use it as-is.
  6. Otherwise look up the first component in `path_lookups`; exits 1 if not found.
- Runs `expand_dots` on the argument before resolution.
- Verifies the resolved path is an accessible directory via `stat`; exits 1 if not.
- Prints the resolved path to stdout on success; all exceptions are caught and exit 1 silently.

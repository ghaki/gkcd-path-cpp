# main_calculate: Methods

## `usage(FILE* out)` — `src/main_calculate.cpp`

- Prints a usage/help message to `out` (stdout for `-h`, stderr for bad invocation).

## `main(int argc, char* argv[])` — `src/main_calculate.cpp`

- Entry point for the `gk-path-calc` binary; expects exactly one argument.
- Prints usage and exits 0 for `-h`; prints usage to stderr and exits 1 for any other wrong argument count.
- Resolution order:
  1. If expression starts with `/`, use it as-is.
  2. If the first component is `-`, use `$OLDPWD`; exits 1 if unset.
  3. If the first component is `~`, use `$HOME`; exits 1 if unset.
  4. If the full path is a directory on disk, use it as-is.
  5. Otherwise look up the first component in `path_lookups`; exits 1 if not found.
- Runs `expand_dots` on the argument before resolution.
- Verifies the resolved path is an accessible directory via `stat`; exits 1 if not.
- Prints the resolved path to stdout on success; all exceptions are caught and exit 1 silently.

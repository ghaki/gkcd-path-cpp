# Calculate: Methods

## `cli_add_calculate(CLI::App& app, Database& db)` — `src/cli/calculate.cpp`

- Registers the `calculate` subcommand (alias `calc`) with one required positional argument `expression`.
- Resolution order:
  1. If expression starts with `/`, use it as-is.
  2. If the first component is `-`, substitute `$OLDPWD`.
  3. If the first component is `~`, substitute `$HOME`.
  4. If the first component is `^`, execute the `git:top` command to get the repository root.
  5. If the full path is a directory on disk, use it as-is.
  6. Otherwise look up the first component in `path_lookups` and expand it; append the remaining path.
- Runs `expand_dots` on the expression before any other resolution step.
- Prints the resolved path to stdout. Does not verify that the path exists (unlike `gk-path-calc`).

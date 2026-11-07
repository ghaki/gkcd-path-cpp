# Expand: Methods

## `git_toplevel(Database& db)` — `src/utils/expand.cpp`

- Looks up the command text stored under the `git:top` alias and executes it, returning its output.
- Returns `std::nullopt` if the alias is missing or the command fails (e.g. not in a git repo).

## `expand(const std::string& s, Database& db)` — `src/utils/expand.cpp`

- Expands `^` tokens to the current git repository root via `git_toplevel`.
- Expands `$VAR` and `${VAR}` tokens by reading from the process environment.
- Expands `%{alias}` tokens by calling `db_command_run`.
- Unknown or failing tokens (bad variable names, missing env vars, failed commands) are left in place or dropped silently — they never abort expansion.
- Does not recursively expand the result of a substitution.

## `expand_dots(const std::string& s)` — `src/utils/expand.cpp`

- Converts runs of 3 or more consecutive dots into an equivalent `../..` chain.
  - `...` → `../..`, `....` → `../../..`, etc.
- Single `.` and `..` are passed through unchanged.
- Operates purely on the string; does not access the filesystem or database.

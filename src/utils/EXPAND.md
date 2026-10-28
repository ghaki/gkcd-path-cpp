# Expand: Methods

## `expand(const std::string& s, Database& db)` — `src/utils/expand.cpp`

- Expands `$VAR` and `${VAR}` tokens by reading from the process environment.
- Expands `%{alias}` tokens by calling `db_lookup_command`.
- Unknown or failing tokens (bad variable names, missing env vars, failed commands) are left in place or dropped silently — they never abort expansion.
- Does not recursively expand the result of a substitution.

## `expand_dots(const std::string& s)` — `src/utils/expand.cpp`

- Converts runs of 3 or more consecutive dots into an equivalent `../..` chain.
  - `...` → `../..`, `....` → `../../..`, etc.
- Single `.` and `..` are passed through unchanged.
- Operates purely on the string; does not access the filesystem or database.

# Format: Inline Functions

## `csv_quote(const std::string& s)` — `src/utils/format.h`

- Wraps `s` in double quotes, escaping any interior `"` as `""` (RFC 4180 style).
- Always returns a quoted string, even if `s` contains no special characters.

## `json_escape(const std::string& s)` — `src/utils/format.h`

- Escapes `"`, `\`, `\n`, `\r`, and `\t` for embedding in a JSON string value.
- Does not add surrounding quotes.

## `yaml_escape(const std::string& s)` — `src/utils/format.h`

- Escapes `"`, `\`, `\n`, `\r`, and `\t` for embedding in a double-quoted YAML scalar.
- Does not add surrounding quotes.

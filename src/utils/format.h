/// @file
/// @brief Output formatting helpers: csv_quote, json_escape, yaml_escape.
#pragma once
#include <cstdio>
#include <string>

/// Wraps @p s in double quotes, escaping interior '"' as '""' (RFC 4180).
/// Always returns a quoted string, even if @p s contains no special characters.
inline std::string csv_quote(const std::string& s) {
  std::string out = "\"";
  for (char c : s) {
    if (c == '"')
      out += "\"\"";
    else
      out += c;
  }
  return out + '"';
}

/// Escapes `"`, `\`, `\n`, `\r`, `\t` for embedding in a JSON string value.
/// Does not add surrounding quotes.
inline std::string json_escape(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '"')
      out += "\\\"";
    else if (c == '\\')
      out += "\\\\";
    else if (c == '\n')
      out += "\\n";
    else if (c == '\r')
      out += "\\r";
    else if (c == '\t')
      out += "\\t";
    else if (static_cast<unsigned char>(c) < 0x20) {
      char buf[7];
      std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
      out += buf;
    } else
      out += c;
  }
  return out;
}

/// Escapes `"`, `\`, `\n`, `\r`, `\t` for embedding in a double-quoted YAML
/// scalar. Does not add surrounding quotes.
inline std::string yaml_escape(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '"')
      out += "\\\"";
    else if (c == '\\')
      out += "\\\\";
    else if (c == '\n')
      out += "\\n";
    else if (c == '\r')
      out += "\\r";
    else if (c == '\t')
      out += "\\t";
    else
      out += c;
  }
  return out;
}

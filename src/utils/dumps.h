/// @file
/// @brief Output functions for path and command data in table, CSV, JSON, and
/// YAML formats.
#pragma once
#include <string>
#include <vector>

/// A generic three-field row for all dump_* output functions.
struct DumpRow {
  std::string symbol;       ///< Short identifier.
  std::string description;  ///< Human-readable label.
  std::string
      expression;  ///< Stored or already-expanded path/command expression.
};

/// Prints @p rows as an ASCII table with @p col3_header as the third column
/// label and @p empty_msg when there are no rows.
void dump_table(const std::vector<DumpRow>& rows,
                const std::string& col3_header,
                const std::string& empty_msg);

/// Prints @p rows as CSV, preceded by a # comment carrying schema_version and
/// table_name, then a symbol,description,expression header row.
void dump_csv(const std::vector<DumpRow>& rows, const std::string& table_name);

/// Prints @p rows as a JSON object:
/// {"schema_version":N,"table":"…","rows":[…]}.
void dump_json(const std::vector<DumpRow>& rows, const std::string& table_name);

/// Prints @p rows as a YAML mapping with schema_version, table, and rows keys.
void dump_yaml(const std::vector<DumpRow>& rows, const std::string& table_name);

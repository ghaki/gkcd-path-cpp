/// @file
/// @brief Output functions for path and command data in table, CSV, JSON, and
/// YAML formats.
#include <cstdio>
#include <string>

#include "database.h"
#include "dumps.h"
#include "format.h"

void dump_table(const std::vector<DumpRow>& rows,
                const std::string& col3_header,
                const std::string& empty_msg) {
  std::printf("%-20s  %-30s  %s\n", "SYMBOL", "DESCRIPTION",
              col3_header.c_str());
  std::printf("%-20s  %-30s  %s\n", "------", "-----------",
              std::string(col3_header.size(), '-').c_str());
  if (rows.empty()) {
    std::puts(empty_msg.c_str());
    return;
  }
  for (const auto& row : rows) {
    std::printf("%-20s  %-30s  %s\n", row.symbol.c_str(),
                row.description.c_str(), row.expression.c_str());
  }
}

void dump_csv(const std::vector<DumpRow>& rows, const std::string& table_name) {
  std::printf("# schema_version=%d, table=\"%s\"\n", GKCD_SCHEMA_VERSION,
              table_name.c_str());
  std::puts("symbol,description,expression");
  for (const auto& row : rows) {
    std::printf("%s,%s,%s\n", csv_quote(row.symbol).c_str(),
                csv_quote(row.description).c_str(),
                csv_quote(row.expression).c_str());
  }
}

void dump_json(const std::vector<DumpRow>& rows,
               const std::string& table_name) {
  std::printf(
      "{\n  \"schema_version\": %d,\n  \"table\": \"%s\",\n  \"rows\": [\n",
      GKCD_SCHEMA_VERSION, json_escape(table_name).c_str());
  for (size_t idx = 0; idx < rows.size(); ++idx) {
    const auto& row = rows[idx];
    std::printf(
        "    "
        "{\"symbol\":\"%s\",\"description\":\"%s\",\"expression\":\"%s\"}%s\n",
        json_escape(row.symbol).c_str(), json_escape(row.description).c_str(),
        json_escape(row.expression).c_str(),
        (idx + 1 < rows.size()) ? "," : "");
  }
  std::printf("  ]\n}\n");
}

void dump_yaml(const std::vector<DumpRow>& rows,
               const std::string& table_name) {
  std::printf("---\nschema_version: %d\ntable: %s\nrows:%s\n",
              GKCD_SCHEMA_VERSION, table_name.c_str(),
              rows.empty() ? " []" : "");
  for (const auto& row : rows) {
    std::printf(
        "  - symbol: \"%s\"\n    description: \"%s\"\n    expression: \"%s\"\n",
        yaml_escape(row.symbol).c_str(), yaml_escape(row.description).c_str(),
        yaml_escape(row.expression).c_str());
  }
}

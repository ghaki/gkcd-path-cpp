#include <gtest/gtest.h>
#include <fcntl.h>
#include <unistd.h>
#include <string>
#include "utils/database.h"
#include "utils/dumps.h"

struct CaptureStdout {
  int saved_ = -1, read_fd_ = -1;
  bool done_ = false;

  CaptureStdout() {
    fflush(stdout);
    int fds[2];
    (void)pipe(fds);
    read_fd_ = fds[0];
    saved_ = dup(STDOUT_FILENO);
    dup2(fds[1], STDOUT_FILENO);
    close(fds[1]);
  }
  std::string get() {
    if (done_) return "";
    done_ = true;
    fflush(stdout);
    dup2(saved_, STDOUT_FILENO);
    close(saved_);
    saved_ = -1;
    std::string out;
    char buf[4096];
    ssize_t n;
    while ((n = read(read_fd_, buf, sizeof(buf))) > 0)
      out.append(buf, n);
    close(read_fd_);
    read_fd_ = -1;
    return out;
  }
  ~CaptureStdout() {
    if (!done_) get();
  }
};

// ── dump_json ─────────────────────────────────────────────────────────────────

TEST(DumpJson, StartsWithBrace) {
  CaptureStdout cap;
  dump_json({}, "commands");
  EXPECT_EQ(cap.get()[0], '{');
}

TEST(DumpJson, ContainsSchemaVersion) {
  CaptureStdout cap;
  dump_json({}, "commands");
  EXPECT_NE(cap.get().find("\"schema_version\": " +
                           std::to_string(GKCD_SCHEMA_VERSION)),
            std::string::npos);
}

TEST(DumpJson, ContainsTableName) {
  CaptureStdout cap;
  dump_json({}, "path_lookups");
  EXPECT_NE(cap.get().find("\"path_lookups\""), std::string::npos);
}

TEST(DumpJson, ContainsRowsKey) {
  CaptureStdout cap;
  dump_json({}, "commands");
  EXPECT_NE(cap.get().find("\"rows\""), std::string::npos);
}

TEST(DumpJson, RowDataEncoded) {
  CaptureStdout cap;
  dump_json({{"sym", "desc", "expr"}}, "commands");
  std::string out = cap.get();
  EXPECT_NE(out.find("\"sym\""), std::string::npos);
  EXPECT_NE(out.find("\"desc\""), std::string::npos);
  EXPECT_NE(out.find("\"expr\""), std::string::npos);
}

TEST(DumpJson, MultipleRowsFirstHasComma) {
  CaptureStdout cap;
  dump_json({{"a", "b", "c"}, {"d", "e", "f"}}, "t");
  std::string out = cap.get();
  // First closing brace of a row object should be followed by ","
  auto pos = out.find('}');
  ASSERT_NE(pos, std::string::npos);
  EXPECT_EQ(out[pos + 1], ',');
}

TEST(DumpJson, LastRowHasNoComma) {
  CaptureStdout cap;
  dump_json({{"a", "b", "c"}, {"d", "e", "f"}}, "t");
  std::string out = cap.get();
  // Second closing brace of a row object should NOT be followed by ","
  auto pos = out.find('}');
  pos = out.find('}', pos + 1);
  ASSERT_NE(pos, std::string::npos);
  EXPECT_NE(out[pos + 1], ',');
}

TEST(DumpJson, SpecialCharsEscaped) {
  CaptureStdout cap;
  dump_json({{"s", "d", "a\"b"}}, "t");
  EXPECT_NE(cap.get().find("\\\""), std::string::npos);
}

// ── dump_yaml ─────────────────────────────────────────────────────────────────

TEST(DumpYaml, StartsWithDocumentMarker) {
  CaptureStdout cap;
  dump_yaml({}, "commands");
  std::string out = cap.get();
  EXPECT_EQ(out.substr(0, 3), "---");
}

TEST(DumpYaml, HasSchemaVersionHeader) {
  CaptureStdout cap;
  dump_yaml({}, "commands");
  EXPECT_NE(cap.get().find("schema_version: " +
                           std::to_string(GKCD_SCHEMA_VERSION)),
            std::string::npos);
}

TEST(DumpYaml, HasTableHeader) {
  CaptureStdout cap;
  dump_yaml({}, "path_lookups");
  EXPECT_NE(cap.get().find("table: path_lookups"), std::string::npos);
}

TEST(DumpYaml, HasRowsKey) {
  CaptureStdout cap;
  dump_yaml({}, "commands");
  EXPECT_NE(cap.get().find("rows:"), std::string::npos);
}

TEST(DumpYaml, EmptyRowsIsEmptyList) {
  CaptureStdout cap;
  dump_yaml({}, "commands");
  EXPECT_NE(cap.get().find("rows: []"), std::string::npos);
}

TEST(DumpYaml, RowIsIndented) {
  CaptureStdout cap;
  dump_yaml({{"sym", "desc", "expr"}}, "commands");
  EXPECT_NE(cap.get().find("  - symbol: \"sym\""), std::string::npos);
}

TEST(DumpYaml, DescriptionAndExpressionIndented) {
  CaptureStdout cap;
  dump_yaml({{"s", "my desc", "my expr"}}, "t");
  std::string out = cap.get();
  EXPECT_NE(out.find("    description: \"my desc\""), std::string::npos);
  EXPECT_NE(out.find("    expression: \"my expr\""), std::string::npos);
}

// ── dump_csv ──────────────────────────────────────────────────────────────────

TEST(DumpCsv, HasCommentHeader) {
  CaptureStdout cap;
  dump_csv({}, "commands");
  std::string out = cap.get();
  EXPECT_EQ(out[0], '#');
  EXPECT_NE(out.find("schema_version=" + std::to_string(GKCD_SCHEMA_VERSION)),
            std::string::npos);
  EXPECT_NE(out.find("table=\"commands\""), std::string::npos);
}

TEST(DumpCsv, HasColumnHeader) {
  CaptureStdout cap;
  dump_csv({}, "commands");
  EXPECT_NE(cap.get().find("symbol,description,expression"), std::string::npos);
}

TEST(DumpCsv, TableNameInComment) {
  CaptureStdout cap;
  dump_csv({}, "path_lookups");
  EXPECT_NE(cap.get().find("table=\"path_lookups\""), std::string::npos);
}

TEST(DumpCsv, RowValuesAreQuoted) {
  CaptureStdout cap;
  dump_csv({{"sym", "desc", "expr"}}, "commands");
  std::string out = cap.get();
  EXPECT_NE(out.find("\"sym\""), std::string::npos);
  EXPECT_NE(out.find("\"expr\""), std::string::npos);
}

TEST(DumpCsv, SpecialCharsEscaped) {
  CaptureStdout cap;
  dump_csv({{"s", "d", "a,b"}}, "t");
  // Value containing comma must be quoted
  EXPECT_NE(cap.get().find("\"a,b\""), std::string::npos);
}

// ── dump_table ────────────────────────────────────────────────────────────────

TEST(DumpTable, HasColumnHeaders) {
  CaptureStdout cap;
  dump_table({}, "COMMAND EXPRESSION", "(no commands)");
  std::string out = cap.get();
  EXPECT_NE(out.find("SYMBOL"), std::string::npos);
  EXPECT_NE(out.find("DESCRIPTION"), std::string::npos);
  EXPECT_NE(out.find("COMMAND EXPRESSION"), std::string::npos);
}

TEST(DumpTable, EmptyShowsMessage) {
  CaptureStdout cap;
  dump_table({}, "COMMAND EXPRESSION", "(no commands)");
  EXPECT_NE(cap.get().find("(no commands)"), std::string::npos);
}

TEST(DumpTable, EmptyMessageVaries) {
  CaptureStdout cap;
  dump_table({}, "PATHWAY EXPRESSION", "(no entries)");
  EXPECT_NE(cap.get().find("(no entries)"), std::string::npos);
}

TEST(DumpTable, RowDataPrinted) {
  CaptureStdout cap;
  dump_table({{"sym", "desc", "expr"}}, "EXPRESSION", "(none)");
  std::string out = cap.get();
  EXPECT_NE(out.find("sym"), std::string::npos);
  EXPECT_NE(out.find("desc"), std::string::npos);
  EXPECT_NE(out.find("expr"), std::string::npos);
}

TEST(DumpTable, SeparatorMatchesCol3Width) {
  CaptureStdout cap;
  dump_table({}, "PATHWAY EXPRESSION", "(no entries)");
  std::string out = cap.get();
  // Separator row should contain exactly 18 dashes for "PATHWAY EXPRESSION"
  EXPECT_NE(out.find("------------------"), std::string::npos);
}

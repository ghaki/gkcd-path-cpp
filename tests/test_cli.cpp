#include <fcntl.h>
#include <gtest/gtest.h>
#include <spdlog/spdlog.h>
#include <unistd.h>
#include <CLI11.hpp>
#include <initializer_list>
#include <string>
#include <vector>
#include "cli/commands.h"
#include "cli/expand.h"
#include "cli/pathways.h"
#include "utils/database.h"

// Use parse(argc, argv) — parse(vector<string>) doesn't route args to
// subcommands correctly in CLI11 2.4.x when called without a program-name
// token.
static void cli_parse(CLI::App& app, std::initializer_list<const char*> il) {
  std::vector<const char*> args = {"test"};
  args.insert(args.end(), il.begin(), il.end());
  app.parse(static_cast<int>(args.size()), args.data());
}

// ── stdout helpers
// ────────────────────────────────────────────────────────────

struct SuppressStdout {
  int saved_ = -1;
  SuppressStdout() {
    fflush(stdout);
    saved_ = dup(STDOUT_FILENO);
    int fd = open("/dev/null", O_WRONLY);
    dup2(fd, STDOUT_FILENO);
    close(fd);
  }
  ~SuppressStdout() {
    if (saved_ >= 0) {
      fflush(stdout);
      dup2(saved_, STDOUT_FILENO);
      close(saved_);
    }
  }
};

struct CaptureStdout {
  int saved_ = -1;
  int read_fd_ = -1;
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
    if (done_)
      return "";
    done_ = true;
    fflush(stdout);
    dup2(saved_, STDOUT_FILENO);
    close(saved_);
    saved_ = -1;
    std::string result;
    char buf[4096];
    ssize_t n;
    while ((n = read(read_fd_, buf, sizeof(buf))) > 0)
      result.append(buf, n);
    close(read_fd_);
    read_fd_ = -1;
    return result;
  }

  ~CaptureStdout() { get(); }
};

// ── fixture
// ───────────────────────────────────────────────────────────────────

class CliTest : public ::testing::Test {
 protected:
  Database db{":memory:"};

  void SetUp() override { spdlog::set_level(spdlog::level::off); }
  void TearDown() override { spdlog::set_level(spdlog::level::info); }
};

// ── pathway set
// ───────────────────────────────────────────────────────────────

TEST_F(CliTest, PathwaySetInsertFullRow) {
  CLI::App app;
  cli_add_pathway_set(app, db);
  cli_parse(app, {"set", "dl", "-d", "Downloads", "-x", "/tmp"});

  auto row = db_pathway_find(db, "dl");
  ASSERT_TRUE(row.has_value());
  EXPECT_EQ(*row, "/tmp");
}

TEST_F(CliTest, PathwaySetUpsertUpdatesExisting) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_set(app, db);
  cli_parse(app, {"set", "dl", "-d", "Downloads", "-x", "/home"});

  EXPECT_EQ(*db_pathway_find(db, "dl"), "/home");
}

TEST_F(CliTest, PathwaySetCompactForm) {
  CLI::App app;
  cli_add_pathway_set(app, db);
  cli_parse(app, {"set", "dl:Downloads=/tmp"});

  EXPECT_EQ(*db_pathway_find(db, "dl"), "/tmp");
}

TEST_F(CliTest, PathwaySetCompactFormWithQuotedDescription) {
  CLI::App app;
  cli_add_pathway_set(app, db);
  cli_parse(app, {"set", "dl:\"My Downloads\"=/tmp"});

  EXPECT_EQ(*db_pathway_find(db, "dl"), "/tmp");
}

TEST_F(CliTest, PathwaySetDescriptionOnlyUpdate) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Old Desc", "/tmp"});

  CLI::App app;
  cli_add_pathway_set(app, db);
  cli_parse(app, {"set", "dl", "-d", "New Desc"});

  EXPECT_EQ(*db_pathway_find(db, "dl"), "/tmp");
}

TEST_F(CliTest, PathwaySetExpressionOnlyUpdate) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/old"});

  CLI::App app;
  cli_add_pathway_set(app, db);
  cli_parse(app, {"set", "dl", "-x", "/new"});

  EXPECT_EQ(*db_pathway_find(db, "dl"), "/new");
}

TEST_F(CliTest, PathwaySetThrowsWhenMissingBothDescAndExpr) {
  CLI::App app;
  cli_add_pathway_set(app, db);
  EXPECT_THROW(cli_parse(app, {"set", "dl"}), std::runtime_error);
}

TEST_F(CliTest, PathwaySetThrowsOnBadCompactForm) {
  CLI::App app;
  cli_add_pathway_set(app, db);
  EXPECT_THROW(cli_parse(app, {"set", "nodescription"}), std::runtime_error);
}

TEST_F(CliTest, PathwaySetThrowsWhenSymbolSpecifiedTwice) {
  CLI::App app;
  cli_add_pathway_set(app, db);
  EXPECT_THROW(
      cli_parse(app, {"set", "dl", "-s", "other", "-d", "Desc", "-x", "/tmp"}),
      std::runtime_error);
}

// ── pathway list
// ──────────────────────────────────────────────────────────────

TEST_F(CliTest, PathwayListTableFormatOutputsHeader) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list"});
  std::string out = cap.get();
  EXPECT_NE(out.find("SYMBOL"), std::string::npos);
  EXPECT_NE(out.find("dl"), std::string::npos);
}

TEST_F(CliTest, PathwayListCsvOutputsHeader) {
  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-C"});
  std::string out = cap.get();
  EXPECT_NE(out.find("symbol,description,expression"), std::string::npos);
}

TEST_F(CliTest, PathwayListJsonOutputsArray) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-J"});
  std::string out = cap.get();
  EXPECT_NE(out.find('['), std::string::npos);
  EXPECT_NE(out.find(']'), std::string::npos);
  EXPECT_NE(out.find("dl"), std::string::npos);
}

TEST_F(CliTest, PathwayListJsonEmptyIsValidArray) {
  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-J"});
  std::string out = cap.get();
  EXPECT_NE(out.find('['), std::string::npos);
  EXPECT_NE(out.find(']'), std::string::npos);
  // Must not start with ']' — that was the bug.
  EXPECT_NE(out[0], ']');
}

TEST_F(CliTest, PathwayListTableEmptyShowsNoEntries) {
  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list"});
  EXPECT_NE(cap.get().find("(no entries)"), std::string::npos);
}

TEST_F(CliTest, PathwayListCsvWithDataOutputsRow) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-C"});
  EXPECT_NE(cap.get().find("dl"), std::string::npos);
}

TEST_F(CliTest, PathwayListThrowsWhenTableMissing) {
  db.exec("DROP TABLE path_lookups;");

  CLI::App app;
  cli_add_pathway_list(app, db);
  SuppressStdout sup;
  EXPECT_THROW(cli_parse(app, {"list"}), std::runtime_error);
}

TEST_F(CliTest, PathwayGetThrowsWhenTableMissing) {
  db.exec("DROP TABLE path_lookups;");

  CLI::App app;
  cli_add_pathway_get(app, db);
  SuppressStdout sup;
  EXPECT_THROW(cli_parse(app, {"get", "dl"}), std::runtime_error);
}

TEST_F(CliTest, PathwayListYamlOutputsEntries) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-Y"});
  std::string out = cap.get();
  EXPECT_NE(out.find("- symbol:"), std::string::npos);
}

// ── pathway get
// ───────────────────────────────────────────────────────────────

TEST_F(CliTest, PathwayGetExistingSymbolPrintsDetails) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_get(app, db);
  CaptureStdout cap;
  cli_parse(app, {"get", "dl"});
  std::string out = cap.get();
  EXPECT_NE(out.find("dl"), std::string::npos);
  EXPECT_NE(out.find("/tmp"), std::string::npos);
}

// ── pathway remove
// ────────────────────────────────────────────────────────────

TEST_F(CliTest, PathwayRemoveDeletesRow) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_pathway_remove(app, db);
  SuppressStdout sup;
  cli_parse(app, {"remove", "dl"});
  EXPECT_FALSE(db_pathway_find(db, "dl").has_value());
}

// ── command list
// ──────────────────────────────────────────────────────────────

TEST_F(CliTest, CommandListTableContainsBuiltinGitTop) {
  CLI::App app;
  cli_add_command_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list"});
  std::string out = cap.get();
  EXPECT_NE(out.find("git:top"), std::string::npos);
}

TEST_F(CliTest, CommandListCsvOutputsHeader) {
  CLI::App app;
  cli_add_command_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-C"});
  std::string out = cap.get();
  EXPECT_NE(out.find("symbol,description,expression"), std::string::npos);
}

TEST_F(CliTest, CommandListJsonOutputsArray) {
  CLI::App app;
  cli_add_command_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-J"});
  std::string out = cap.get();
  EXPECT_NE(out.find('['), std::string::npos);
  EXPECT_NE(out.find(']'), std::string::npos);
}

TEST_F(CliTest, CommandListJsonEmptyIsValidArray) {
  // Remove the seeded git:top command so the list is empty.
  db.exec("DELETE FROM commands;");

  CLI::App app;
  cli_add_command_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-J"});
  std::string out = cap.get();
  EXPECT_NE(out.find('['), std::string::npos);
  EXPECT_NE(out.find(']'), std::string::npos);
  // Must not start with ']' — that was the bug.
  EXPECT_NE(out[0], ']');
}

TEST_F(CliTest, CommandListTableEmptyShowsNoCommands) {
  db.exec("DELETE FROM commands;");

  CLI::App app;
  cli_add_command_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list"});
  EXPECT_NE(cap.get().find("(no commands)"), std::string::npos);
}

TEST_F(CliTest, CommandListYamlOutputsEntries) {
  CLI::App app;
  cli_add_command_list(app, db);
  CaptureStdout cap;
  cli_parse(app, {"list", "-Y"});
  EXPECT_NE(cap.get().find("- symbol:"), std::string::npos);
}

TEST_F(CliTest, CommandListThrowsWhenTableMissing) {
  db.exec("DROP TABLE commands;");

  CLI::App app;
  cli_add_command_list(app, db);
  SuppressStdout sup;
  EXPECT_THROW(cli_parse(app, {"list"}), std::runtime_error);
}

TEST_F(CliTest, CommandGetThrowsWhenTableMissing) {
  db.exec("DROP TABLE commands;");

  CLI::App app;
  cli_add_command_get(app, db);
  SuppressStdout sup;
  EXPECT_THROW(cli_parse(app, {"get", "git:top"}), std::runtime_error);
}

// ── command get
// ───────────────────────────────────────────────────────────────

TEST_F(CliTest, CommandGetExistingCommandPrintsDetails) {
  CLI::App app;
  cli_add_command_get(app, db);
  CaptureStdout cap;
  cli_parse(app, {"get", "git:top"});
  std::string out = cap.get();
  EXPECT_NE(out.find("git:top"), std::string::npos);
}

// ── command remove
// ────────────────────────────────────────────────────────────

TEST_F(CliTest, CommandRemoveDeletesRow) {
  CLI::App app;
  cli_add_command_remove(app, db);
  SuppressStdout sup;
  cli_parse(app, {"remove", "git:top"});
  EXPECT_FALSE(db_command_find(db, "git:top").has_value());
}

// ── calculate (expand)
// ────────────────────────────────────────────────────────

TEST_F(CliTest, CalculateAbsolutePathPassthrough) {
  CLI::App app;
  cli_add_expand(app, db);
  CaptureStdout cap;
  cli_parse(app, {"calculate", "/tmp"});
  EXPECT_EQ(cap.get(), "/tmp\n");
}

TEST_F(CliTest, CalculateKnownPathwayExpands) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});

  CLI::App app;
  cli_add_expand(app, db);
  CaptureStdout cap;
  cli_parse(app, {"calculate", "dl"});
  EXPECT_EQ(cap.get(), "/tmp\n");
}

TEST_F(CliTest, CalculateUnknownSymbolFallsBackToInput) {
  CLI::App app;
  cli_add_expand(app, db);
  CaptureStdout cap;
  cli_parse(app, {"calculate", "no_such_sym"});
  EXPECT_EQ(cap.get(), "no_such_sym\n");
}

#include <gtest/gtest.h>
#include <cstdlib>
#include "utils/database.h"
#include "utils/expand.h"

class ResolveTest : public ::testing::Test {
 protected:
  Database db{":memory:"};
};

// ── Absolute path passthrough
// ─────────────────────────────────────────────────

TEST_F(ResolveTest, AbsolutePathReturnedAsIs) {
  auto r = resolve_expression("/usr/local/bin", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/usr/local/bin");
}

TEST_F(ResolveTest, AbsolutePathCollapsesRedundantSlashes) {
  auto r = resolve_expression("/usr//local///bin", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/usr/local/bin");
}

TEST_F(ResolveTest, AbsolutePathWithDots) {
  auto r = resolve_expression("/usr/.../bin", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/usr/../../bin");
}

// ── "-" → $OLDPWD
// ─────────────────────────────────────────────────────────────

TEST_F(ResolveTest, DashExpandsOldpwd) {
  setenv("OLDPWD", "/tmp", 1);
  auto r = resolve_expression("-", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp");
  unsetenv("OLDPWD");
}

TEST_F(ResolveTest, DashWithSubpath) {
  setenv("OLDPWD", "/tmp", 1);
  auto r = resolve_expression("-/sub", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp/sub");
  unsetenv("OLDPWD");
}

TEST_F(ResolveTest, DashNulloptWhenOldpwdUnset) {
  unsetenv("OLDPWD");
  EXPECT_FALSE(resolve_expression("-", db).has_value());
}

// ── "~" → $HOME
// ───────────────────────────────────────────────────────────────

TEST_F(ResolveTest, TildeExpandsHome) {
  setenv("HOME", "/home/user", 1);
  auto r = resolve_expression("~", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/home/user");
}

TEST_F(ResolveTest, TildeWithSubpath) {
  setenv("HOME", "/home/user", 1);
  auto r = resolve_expression("~/projects", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/home/user/projects");
}

TEST_F(ResolveTest, TildeNulloptWhenHomeUnset) {
  unsetenv("HOME");
  EXPECT_FALSE(resolve_expression("~", db).has_value());
  setenv("HOME", "/home/user", 1);  // restore so other tests aren't affected
}

// ── "^" → git root
// ────────────────────────────────────────────────────────────

TEST_F(ResolveTest, CaretExpandsGitRoot) {
  db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                 {"echo /repo", "git:top"});
  auto r = resolve_expression("^", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/repo");
}

TEST_F(ResolveTest, CaretWithSubpath) {
  db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                 {"echo /repo", "git:top"});
  auto r = resolve_expression("^/src", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/repo/src");
}

TEST_F(ResolveTest, CaretNulloptWhenGitFails) {
  db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                 {"false", "git:top"});
  EXPECT_FALSE(resolve_expression("^", db).has_value());
}

// ── Filesystem stat fallback
// ──────────────────────────────────────────────────

TEST_F(ResolveTest, ExistingDirectoryReturnedAsIs) {
  auto r = resolve_expression("/tmp", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp");
}

// ── Pathway symbol lookup
// ─────────────────────────────────────────────────────

TEST_F(ResolveTest, PathwaySymbolExpands) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});
  auto r = resolve_expression("dl", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp");
}

TEST_F(ResolveTest, PathwaySymbolWithSubpath) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});
  auto r = resolve_expression("dl/sub", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp/sub");
}

TEST_F(ResolveTest, PathwaySymbolCollapsesDuplicateSlashes) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp/"});
  auto r = resolve_expression("dl/sub", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp/sub");
}

TEST_F(ResolveTest, UnknownSymbolReturnsNullopt) {
  EXPECT_FALSE(resolve_expression("no_such_symbol", db).has_value());
}

// ── expand_dots applied before resolution ────────────────────────────────────

TEST_F(ResolveTest, DotsExpandedBeforePathwayLookup) {
  db.exec_params(
      "INSERT INTO path_lookups (symbol, description, expression) VALUES (?, "
      "?, ?);",
      {"dl", "Downloads", "/tmp"});
  // "..." → "../..", so this resolves as a relative path string; the symbol
  // "dl" is still looked up correctly when it appears as the first component
  auto r = resolve_expression("dl/...", db);
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(*r, "/tmp/../..");
}

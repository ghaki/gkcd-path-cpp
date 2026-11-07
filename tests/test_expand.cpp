#include <gtest/gtest.h>
#include <cstdlib>
#include "utils/expand.h"
#include "utils/database.h"

class ExpandTest : public ::testing::Test {
protected:
    Database db{":memory:"};
};

// ── Literal passthrough ───────────────────────────────────────────────────

TEST_F(ExpandTest, LiteralPassthrough) {
    EXPECT_EQ(expand("hello/world", db), "hello/world");
}

TEST_F(ExpandTest, EmptyString) {
    EXPECT_EQ(expand("", db), "");
}

// ── $VAR / ${VAR} ─────────────────────────────────────────────────────────

TEST_F(ExpandTest, BareEnvVar) {
    setenv("GKPATH_TEST", "/some/path", 1);
    EXPECT_EQ(expand("$GKPATH_TEST", db), "/some/path");
    unsetenv("GKPATH_TEST");
}

TEST_F(ExpandTest, BracedEnvVar) {
    setenv("GKPATH_TEST", "/some/path", 1);
    EXPECT_EQ(expand("${GKPATH_TEST}", db), "/some/path");
    unsetenv("GKPATH_TEST");
}

TEST_F(ExpandTest, EnvVarMidString) {
    setenv("GKPATH_TEST", "middle", 1);
    EXPECT_EQ(expand("before/$GKPATH_TEST/after", db), "before/middle/after");
    unsetenv("GKPATH_TEST");
}

TEST_F(ExpandTest, MissingEnvVarDropped) {
    unsetenv("GKPATH_TEST");
    EXPECT_EQ(expand("$GKPATH_TEST", db), "");
}

TEST_F(ExpandTest, LoneDollarPassthrough) {
    EXPECT_EQ(expand("foo$", db), "foo$");
}

// ── %{alias} ──────────────────────────────────────────────────────────────

TEST_F(ExpandTest, CommandAlias) {
    db.exec_params("INSERT INTO commands (symbol, expression) VALUES (?, ?);",
                   {"myalias", "echo /repo/root"});
    EXPECT_EQ(expand("%{myalias}", db), "/repo/root");
}

TEST_F(ExpandTest, CommandAliasInPath) {
    db.exec_params("INSERT INTO commands (symbol, expression) VALUES (?, ?);",
                   {"myalias", "echo /repo/root"});
    EXPECT_EQ(expand("%{myalias}/sub", db), "/repo/root/sub");
}

TEST_F(ExpandTest, UnknownAliasLeftInPlace) {
    EXPECT_EQ(expand("%{nonexistent}", db), "%{nonexistent}");
}

// ── ^ (git top) ───────────────────────────────────────────────────────────

TEST_F(ExpandTest, CaretExpandsViaGitTop) {
    // Override the seeded git:top command with a predictable echo
    db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                   {"echo /mock/repo", "git:top"});
    EXPECT_EQ(expand("^", db), "/mock/repo");
}

TEST_F(ExpandTest, CaretWithSubpath) {
    db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                   {"echo /mock/repo", "git:top"});
    EXPECT_EQ(expand("^/src", db), "/mock/repo/src");
}

TEST_F(ExpandTest, CaretLeftInPlaceWhenCommandFails) {
    db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                   {"false", "git:top"});
    EXPECT_EQ(expand("^", db), "^");
}

// ── trailing slash / collapse_slashes ─────────────────────────────────────
// expand() preserves slashes as-is; collapse_slashes() is applied by
// calculate to prevent "dl/foo" with dl="~/Downloads/" yielding "//".

TEST_F(ExpandTest, TrailingSlashPreservedByExpand) {
    setenv("GKPATH_TEST", "/some/path/", 1);
    EXPECT_EQ(expand("$GKPATH_TEST", db), "/some/path/");
    unsetenv("GKPATH_TEST");
}

TEST(CollapseSlashes, NoOp)           { EXPECT_EQ(collapse_slashes("/a/b/c"),    "/a/b/c"); }
TEST(CollapseSlashes, TrailingSlash)  { EXPECT_EQ(collapse_slashes("/a/b/"),     "/a/b/"); }
TEST(CollapseSlashes, DoubleSlash)    { EXPECT_EQ(collapse_slashes("/a//b"),     "/a/b"); }
TEST(CollapseSlashes, MultiSlash)     { EXPECT_EQ(collapse_slashes("/a///b"),    "/a/b"); }
TEST(CollapseSlashes, TrailingDouble) { EXPECT_EQ(collapse_slashes("/a/b//"),    "/a/b/"); }
TEST(CollapseSlashes, LeadingDouble)  { EXPECT_EQ(collapse_slashes("//host/b"),  "//host/b"); }
TEST(CollapseSlashes, Empty)          { EXPECT_EQ(collapse_slashes(""),          ""); }

// ── git_toplevel ──────────────────────────────────────────────────────────

TEST_F(ExpandTest, GitToplevelReturnsOutput) {
    db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                   {"echo /mock/repo", "git:top"});
    auto result = git_toplevel(db);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "/mock/repo");
}

TEST_F(ExpandTest, GitToplevelNulloptOnFailure) {
    db.exec_params("UPDATE commands SET expression = ? WHERE symbol = ?;",
                   {"false", "git:top"});
    EXPECT_FALSE(git_toplevel(db).has_value());
}

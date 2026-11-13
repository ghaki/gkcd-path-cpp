#include <gtest/gtest.h>
#include <sys/stat.h>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "utils/helpers.h"

// ── mkdir_p
// ───────────────────────────────────────────────────────────────────

class MkdirPTest : public ::testing::Test {
 protected:
  std::string base;

  void SetUp() override {
    const char* tmp = std::getenv("TMPDIR");
    std::string tmpl = std::string(tmp ? tmp : "/tmp") + "/gkcd_test_XXXXXX";
    char buf[PATH_MAX];
    snprintf(buf, sizeof(buf), "%s", tmpl.c_str());
    ASSERT_NE(mkdtemp(buf), nullptr);
    base = buf;
  }

  void TearDown() override {
    // best-effort cleanup; rmdir only removes empty dirs, which is fine here
    rmdir((base + "/a/b/c").c_str());
    rmdir((base + "/a/b").c_str());
    rmdir((base + "/a").c_str());
    rmdir(base.c_str());
  }

  static bool is_dir(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
  }
};

TEST_F(MkdirPTest, CreatesNewDirectory) {
  EXPECT_TRUE(mkdir_p(base));
  EXPECT_TRUE(is_dir(base));
}

TEST_F(MkdirPTest, CreatesNestedDirectories) {
  std::string nested = base + "/a/b/c";
  EXPECT_TRUE(mkdir_p(nested));
  EXPECT_TRUE(is_dir(nested));
}

TEST_F(MkdirPTest, ReturnsTrueIfAlreadyExists) {
  ASSERT_TRUE(mkdir_p(base));
  EXPECT_TRUE(mkdir_p(base));
}

TEST_F(MkdirPTest, ReturnsFalseUnderNonDirectory) {
  // Create a plain file then try to make a directory under it.
  ASSERT_TRUE(mkdir_p(base));
  std::string file = base + "/not_a_dir";
  FILE* f = fopen(file.c_str(), "w");
  ASSERT_NE(f, nullptr);
  fclose(f);

  EXPECT_FALSE(mkdir_p(file + "/subdir"));
  unlink(file.c_str());
}

TEST_F(MkdirPTest, ReturnsFalseWhenPathIsFile) {
  // mkdir_p on a path that exists as a plain file must return false.
  ASSERT_TRUE(mkdir_p(base));
  std::string file = base + "/regular_file";
  FILE* f = fopen(file.c_str(), "w");
  ASSERT_NE(f, nullptr);
  fclose(f);

  EXPECT_FALSE(mkdir_p(file));
  unlink(file.c_str());
}

// ── capture_command_stdout ───────────────────────────────────────────────────

TEST(CaptureCommandStdout, ReturnsOutputOfCommand) {
  auto result = capture_command_stdout("echo hello");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "hello");
}

TEST(CaptureCommandStdout, StripsTrailingNewline) {
  auto result = capture_command_stdout("printf 'foo\\n'");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "foo");
}

TEST(CaptureCommandStdout, StripsMultipleTrailingNewlines) {
  auto result = capture_command_stdout("printf 'bar\\n\\n'");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "bar");
}

TEST(CaptureCommandStdout, PreservesInternalNewlines) {
  auto result = capture_command_stdout("printf 'a\\nb'");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "a\nb");
}

TEST(CaptureCommandStdout, ReturnsEmptyStringForNoOutput) {
  auto result = capture_command_stdout("true");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "");
}

TEST(CaptureCommandStdout, ReturnsNulloptOnNonZeroExit) {
  auto result = capture_command_stdout("false");
  EXPECT_FALSE(result.has_value());
}

TEST(CaptureCommandStdout, ReturnsNulloptForUnknownCommand) {
  auto result = capture_command_stdout("__gkcd_no_such_command_xyz__");
  EXPECT_FALSE(result.has_value());
}

TEST(CaptureCommandStdout, DoesNotCaptureStderr) {
  // stderr is redirected to /dev/null; only stdout is returned
  auto result = capture_command_stdout("echo out; echo err >&2");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "out");
}

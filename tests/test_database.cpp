#include <gtest/gtest.h>
#include <sys/stat.h>
#include <unistd.h>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include "utils/database.h"

static bool is_dir(const std::string& path) {
  struct stat st;
  return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

class DbFilePathTest : public ::testing::Test {
 protected:
  std::string tmpdir_;

  void SetUp() override {
    const char* tmp = std::getenv("TMPDIR");
    char buf[PATH_MAX];
    snprintf(buf, sizeof(buf), "%s/gkcd_dbtest_XXXXXX", tmp ? tmp : "/tmp");
    ASSERT_NE(mkdtemp(buf), nullptr);
    tmpdir_ = buf;

    // Save and clear env vars that db_file_path() reads.
    save_env("GKCD_DATABASE");
    save_env("HOME");
    unsetenv("GKCD_DATABASE");
  }

  void TearDown() override {
    restore_env("GKCD_DATABASE");
    restore_env("HOME");
    // Remove temp tree created during the test.
    std::string cmd = "rm -rf " + tmpdir_;
    (void)system(cmd.c_str());
  }

 private:
  struct SavedVar {
    std::string value;
    bool was_set = false;
  };
  std::map<std::string, SavedVar> saved_;

  void save_env(const char* name) {
    SavedVar sv;
    if (const char* v = std::getenv(name)) {
      sv.value = v;
      sv.was_set = true;
    }
    saved_[name] = sv;
  }
  void restore_env(const char* name) {
    auto it = saved_.find(name);
    if (it == saved_.end())
      return;
    if (it->second.was_set)
      setenv(name, it->second.value.c_str(), 1);
    else
      unsetenv(name);
  }
};

// ── GKCD_DATABASE env var
// ─────────────────────────────────────────────────────

TEST_F(DbFilePathTest, UsesGkcdDatabaseEnvVar) {
  std::string db_path = tmpdir_ + "/custom.db";
  setenv("GKCD_DATABASE", db_path.c_str(), 1);

  EXPECT_EQ(db_file_path(), db_path);
  EXPECT_TRUE(is_dir(tmpdir_));
}

TEST_F(DbFilePathTest, GkcdDatabaseCreatesNestedParentDir) {
  std::string db_path = tmpdir_ + "/a/b/c/my.db";
  setenv("GKCD_DATABASE", db_path.c_str(), 1);

  EXPECT_EQ(db_file_path(), db_path);
  EXPECT_TRUE(is_dir(tmpdir_ + "/a/b/c"));
}

TEST_F(DbFilePathTest, GkcdDatabaseWithNoSlashNeedNoMkdir) {
  // A bare filename has no parent dir to create; function just returns it.
  setenv("GKCD_DATABASE", "bare.db", 1);
  EXPECT_EQ(db_file_path(), "bare.db");
}

// ── HOME fallback
// ─────────────────────────────────────────────────────────────

TEST_F(DbFilePathTest, FallsBackToHomeDotLocalState) {
  setenv("HOME", tmpdir_.c_str(), 1);

  EXPECT_EQ(db_file_path(), tmpdir_ + "/.local/state/gkcd-paths.db");
  EXPECT_TRUE(is_dir(tmpdir_ + "/.local/state"));
}

TEST_F(DbFilePathTest, FallsBackToDotWhenHomeUnset) {
  unsetenv("HOME");

  // Redirect "." to tmpdir so we don't litter the real CWD.
  char old_cwd[PATH_MAX];
  ASSERT_NE(getcwd(old_cwd, sizeof(old_cwd)), nullptr);
  ASSERT_EQ(chdir(tmpdir_.c_str()), 0);

  EXPECT_EQ(db_file_path(), "./.local/state/gkcd-paths.db");
  EXPECT_TRUE(is_dir("./.local/state"));

  chdir(old_cwd);
}

// ── mkdir_p failure
// ───────────────────────────────────────────────────────────

TEST_F(DbFilePathTest, ThrowsWhenParentDirCannotBeCreated) {
  // Plant a regular file where mkdir_p would need to create a directory.
  std::string blocker = tmpdir_ + "/notadir";
  FILE* f = fopen(blocker.c_str(), "w");
  ASSERT_NE(f, nullptr);
  fclose(f);

  setenv("GKCD_DATABASE", (blocker + "/sub/my.db").c_str(), 1);
  EXPECT_THROW(db_file_path(), std::runtime_error);
}

// ── Database constructor error path
// ─────────────────────────────────────────────

TEST(DatabaseConstructor, ThrowsWhenPathUnreachable) {
  // /dev/null is a character device, not a directory; sqlite3_open fails.
  EXPECT_THROW(Database{"/dev/null/fake.db"}, std::runtime_error);
}

// ── Database read-only constructor
// ───────────────────────────────────────────

static std::string make_tmp_db_path() {
  const char* tmp = std::getenv("TMPDIR");
  char buf[PATH_MAX];
  std::snprintf(buf, sizeof(buf), "%s/gkcd_ro_XXXXXX", tmp ? tmp : "/tmp");
  int fd = mkstemp(buf);
  close(fd);
  unlink(buf);  // remove so Database write-mode creates a fresh file
  return buf;
}

TEST(DatabaseReadOnly, SucceedsOnValidDatabase) {
  std::string path = make_tmp_db_path();
  { Database db(path); }  // init schema v1 via write-mode
  EXPECT_NO_THROW({ Database ro(path, true); });
  unlink(path.c_str());
}

TEST(DatabaseReadOnly, ThrowsSchemaErrorWhenVersionWrong) {
  std::string path = make_tmp_db_path();
  {
    Database db(path);
    db.exec("UPDATE _meta SET value='0' WHERE key='schema_version';");
  }
  EXPECT_THROW({ Database ro(path, true); }, DatabaseSchemaError);
  unlink(path.c_str());
}

TEST(DatabaseReadOnly, UsesInMemoryFallbackWhenFileAbsent) {
  // File doesn't exist: should succeed with empty in-memory DB (not throw)
  // so passthrough expressions like absolute paths still work.
  EXPECT_NO_THROW(Database("/nonexistent/path/ro.db", true));
}

// ── Database::exec() error path
// ───────────────────────────────────────────────

TEST(DatabaseExec, ThrowsOnSqlError) {
  Database db{":memory:"};
  EXPECT_THROW(db.exec("THIS IS NOT VALID SQL;;;"), std::runtime_error);
}

TEST(DatabaseExec, ThrowsOnConstraintViolation) {
  Database db{":memory:"};
  db.exec("CREATE TABLE t (id INTEGER PRIMARY KEY, v TEXT NOT NULL UNIQUE);");
  db.exec("INSERT INTO t VALUES (1, 'a');");
  EXPECT_THROW(db.exec("INSERT INTO t VALUES (1, 'a');"), std::runtime_error);
}

// ── Database::exec_params() error paths ──────────────────────────────────────

TEST(DatabaseExecParams, ThrowsOnInvalidSql) {
  Database db{":memory:"};
  EXPECT_THROW(db.exec_params("NOT SQL AT ALL", {}), std::runtime_error);
}

TEST(DatabaseExecParams, ThrowsWhenStepReturnsRow) {
  // exec_params expects SQLITE_DONE; a bare SELECT returns SQLITE_ROW.
  Database db{":memory:"};
  EXPECT_THROW(db.exec_params("SELECT 1;", {}), std::runtime_error);
}

// ── db_command_find / db_pathway_find prepare-fail paths ─────────────────────

TEST(DbCommandFind, ReturnsNulloptWhenTableMissing) {
  Database db{":memory:"};
  db.exec("DROP TABLE commands;");
  EXPECT_FALSE(db_command_find(db, "git:top").has_value());
}

TEST(DbPathwayFind, ReturnsNulloptWhenTableMissing) {
  Database db{":memory:"};
  db.exec("DROP TABLE path_lookups;");
  EXPECT_FALSE(db_pathway_find(db, "dl").has_value());
}

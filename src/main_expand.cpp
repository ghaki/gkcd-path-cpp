/// @file
/// @brief Entry point for gkcd-path-expand: resolves a path expression to an
///        accessible directory and prints it, or exits 1 silently on failure.
#include <sys/stat.h>
#include <cstdio>
#include "utils/database.h"
#include "utils/expand.h"
#include "version.h"

/// Prints "<program-name> <version>" to @p out.
static void version(FILE* out) {  // GCOV_EXCL_START
  std::fprintf(out, "%s %s\n", GKCD_EXPAND_PROGRAM, GKCD_COMMON_VERSION);
}  // GCOV_EXCL_STOP

/// Prints the usage/help message to @p out.
/// Pass stdout for -h/--help; pass stderr for bad-invocation paths.
static void usage(FILE* out) {  // GCOV_EXCL_START
  std::fprintf(out, "%s\n", GKCD_EXPAND_DESCRIPTION);
  std::fprintf(out, "Usage: %s <expression>\n", GKCD_EXPAND_PROGRAM);

  std::fputs(
      "\n"
      "Expands the first path component against stored path lookups and "
      "prints\n"
      "the result if it is an accessible directory, then exits 0. Exits 1 "
      "with\n"
      "no output if the lookup fails or the path does not exist.\n"
      "\n"
      "  <expression>  Path expression whose first component is a lookup "
      "name,\n"
      "                '-' ($OLDPWD), or '~' ($HOME). Remaining components "
      "are\n"
      "                appended verbatim. '...' expands to '../..', etc.\n"
      "\n"
      "Options:\n"
      "  -h, --help       Show this help and exit.\n"
      "  -v, --version    Show versioning information and exit.\n"
      "\n"
      "Examples:\n",
      out);

  std::fprintf(out,
               "  %s docs\n"
               "  %s docs/subdir\n"
               "  %s docs/...\n"
               "  %s -/subdir\n"
               "  %s ~/projects\n",
               GKCD_EXPAND_PROGRAM, GKCD_EXPAND_PROGRAM, GKCD_EXPAND_PROGRAM,
               GKCD_EXPAND_PROGRAM, GKCD_EXPAND_PROGRAM);
}  // GCOV_EXCL_STOP

/// Entry point for the gkcd-path-expand binary.
/// Expects exactly one argument (the path expression), or these options.
///
///   - -h/--help prints usage to stdout and exits 0.
///   - -v/--version prints the version string and exits 0.
///
/// Delegates resolution to resolve_expression(); exits 1 on nullopt.
/// Verifies the resolved path is an accessible directory; exits 1 if not.
/// All exceptions are caught and exit 1 silently.
int main(int argc, char* argv[]) {  // GCOV_EXCL_START
  if (argc != 2) {
    usage(stderr);
    return 1;
  }
  auto arg1 = std::string(argv[1]);
  if (arg1 == "-h" || arg1 == "--help") {
    usage(stdout);
    return 0;
  } else if (arg1 == "-v" || arg1 == "--version") {
    version(stdout);
    return 0;
  }

  try {
    Database db(db_file_path(), /*read_only=*/true);

    auto product = resolve_expression(argv[1], db);
    if (!product)
      return 1;

    struct stat st;
    if (stat(product->c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
      return 1;

    std::puts(product->c_str());
  } catch (const DatabaseSchemaError& e) {
    std::fprintf(stderr, "gkcd-path-expand: %s\n", e.what());
    return 1;
  } catch (...) {
    return 1;
  }

  return 0;
}  // GCOV_EXCL_STOP

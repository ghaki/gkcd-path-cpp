/// @file
/// @brief Entry point for gkcd-path-expand: resolves a path expression to an
///        accessible directory and prints it, or exits 1 silently on failure.
#include <sys/stat.h>
#include <cstdio>
#include <stdexcept>
#include <string>
#include "utils/database.h"
#include "utils/expand.h"
#include "version.h"

/// Prints "<program-name> <version>" to @p out.
static void version(FILE* out) {  // GCOV_EXCL_START
  std::fprintf(out, "%s %s\n", GKCD_EXPAND_PROGRAM, GKCD_COMMON_VERSION);
}  // GCOV_EXCL_STOP

/// Prints the usage/help message to @p out.
/// Pass stdout for -h/--help; pass stderr for bad-invocation paths.
/// If @p error is non-null it is printed to stderr after the usage.
static void usage(FILE* out, const char* error = nullptr) {  // GCOV_EXCL_START
  std::fprintf(out, "%s\n", GKCD_EXPAND_DESCRIPTION);
  std::fprintf(out, "Usage: %s [-D] <expression>\n", GKCD_EXPAND_PROGRAM);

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
      "  -D, --debug      Print errors to stderr instead of exiting silently.\n"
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

  if (error)
    std::fprintf(stderr, "\n%s [ERROR] %s\n", GKCD_EXPAND_PROGRAM, error);
}  // GCOV_EXCL_STOP

/// Entry point for the gkcd-path-expand binary.
/// Accepts an optional -D/--debug flag and exactly one positional expression.
///
///   - -D/--debug enables error output for otherwise-silent failures.
///   - -h/--help prints usage to stdout and exits 0.
///   - -v/--version prints the version string and exits 0.
///
/// Delegates resolution to resolve_expression(); exits 1 on nullopt.
/// Verifies the resolved path is an accessible directory; exits 1 if not.
/// DatabaseSchemaError is always printed; all other exceptions are silent
/// unless -D is active.
int main(int argc, char* argv[]) {  // GCOV_EXCL_START
  bool debug = false;
  const char* expression = nullptr;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "-h" || arg == "--help") {
      usage(stdout);
      return 0;
    }
    if (arg == "-v" || arg == "--version") {
      version(stdout);
      return 0;
    }

    if (arg == "-D" || arg == "--debug") {
      debug = true;
    } else if (!expression) {
      expression = argv[i];
    } else {
      usage(stderr, "unexpected argument");
      return 1;
    }
  }

  if (!expression) {
    usage(stderr, "specify expression to expand");
    return 1;
  }

  try {
    Database db(db_file_path(), /*read_only=*/true);

    auto product = resolve_expression(expression, db);
    if (!product) {
      if (debug)
        std::fprintf(stderr, "%s [ERROR] could not resolve: \"%s\"\n",
                     GKCD_EXPAND_PROGRAM, expression);
      return 1;
    }

    struct stat st;
    if (stat(product->c_str(), &st) != 0) {
      if (debug)
        std::fprintf(stderr, "%s [ERROR] path does not exist: \"%s\"\n",
                     GKCD_EXPAND_PROGRAM, product->c_str());
      return 1;
    }
    if (!S_ISDIR(st.st_mode)) {
      std::fprintf(stderr, "%s [ERROR] resolved as filename: \"%s\"\n",
                   GKCD_EXPAND_PROGRAM, product->c_str());
      return 1;
    }

    std::puts(product->c_str());
  } catch (const DatabaseSchemaError& e) {
    std::fprintf(stderr, "%s [ERROR] %s\n", GKCD_EXPAND_PROGRAM, e.what());
    return 1;
  } catch (const std::exception& e) {
    if (debug)
      std::fprintf(stderr, "%s [ERROR] %s\n", GKCD_EXPAND_PROGRAM, e.what());
    return 1;
  } catch (...) {
    std::fprintf(stderr, "%s [ERROR] unknown error\n", GKCD_EXPAND_PROGRAM);
    return 1;
  }

  return 0;
}  // GCOV_EXCL_STOP

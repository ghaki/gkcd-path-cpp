#include "utils/database.h"
#include "utils/expand.h"
#include "version.h"
#include <cstdio>
#include <string>
#include <sys/stat.h>

static void version(FILE* out) {
    std::fprintf(out, "%s %s\n", GKCD_PATH_CALC_PROGRAM, GKCD_PATH_VERSION);
}

static void usage(FILE* out) {
    std::fprintf(out, "%s\n", GKCD_PATH_CALC_DESCRIPTION);
    std::fprintf(out, "Usage: %s <expression>\n", GKCD_PATH_CALC_PROGRAM);

    std::fputs(
        "\n"
        "Expands the first path component against stored path lookups and prints\n"
        "the result if it is an accessible directory, then exits 0. Exits 1 with\n"
        "no output if the lookup fails or the path does not exist.\n"
        "\n"
        "  <expression>  Path expression whose first component is a lookup name,\n"
        "                '-' ($OLDPWD), or '~' ($HOME). Remaining components are\n"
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
        GKCD_PATH_CALC_PROGRAM,
        GKCD_PATH_CALC_PROGRAM,
        GKCD_PATH_CALC_PROGRAM,
        GKCD_PATH_CALC_PROGRAM,
        GKCD_PATH_CALC_PROGRAM);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        usage(stderr);
        return 1;
    }
    auto arg1 = std::string(argv[1]);
    if (arg1 == "-h" || arg1 == "--help") {
        usage(stdout);
        return 0;
    }
    else if (arg1 == "-v" || arg1 == "--version") {
        version(stdout);
        return 0;
    }

    try {
        Database db(db_file_path());

        std::string s = expand_dots(argv[1]);

        std::string expanded;
        if (!s.empty() && s[0] == '/') {
            expanded = s;
        } else {
            auto sep = s.find('/');
            std::string first = (sep == std::string::npos) ? s : s.substr(0, sep);
            std::string rest  = (sep == std::string::npos) ? "" : s.substr(sep);

            std::string base;
            if (first == "-") {
                const char* oldpwd = std::getenv("OLDPWD");
                if (!oldpwd) return 1;
                base = oldpwd;
            } else if (first == "~") {
                const char* home = std::getenv("HOME");
                if (!home) return 1;
                base = home;
            } else if (first == "^") {
                auto top = git_toplevel(db);
                if (!top) return 1;
                base = *top;
            } else {
                struct stat st_s;
                if (stat(s.c_str(), &st_s) == 0 && S_ISDIR(st_s.st_mode)) {
                    expanded = s;
                } else {
                    auto stored = db_find_lookup(db, first);
                    if (!stored) return 1;
                    base = expand(*stored, db);
                }
            }
            if (expanded.empty())
                expanded = collapse_slashes(base + rest);
        }

        struct stat st;
        if (stat(expanded.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
            return 1;

        std::puts(expanded.c_str());
    } catch (...) {
        return 1;
    }

    return 0;
}

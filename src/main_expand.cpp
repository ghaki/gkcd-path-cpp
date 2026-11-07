#include "utils/database.h"
#include "utils/expand.h"
#include "version.h"
#include <cstdio>
#include <string>
#include <sys/stat.h>

static void version(FILE* out) {
    std::fprintf(out, "%s %s\n", GKCD_EXPAND_PROGRAM, GKCD_COMMON_VERSION);
}

static void usage(FILE* out) {
    std::fprintf(out, "%s\n", GKCD_EXPAND_DESCRIPTION);
    std::fprintf(out, "Usage: %s <expression>\n", GKCD_EXPAND_PROGRAM);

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
        GKCD_EXPAND_PROGRAM,
        GKCD_EXPAND_PROGRAM,
        GKCD_EXPAND_PROGRAM,
        GKCD_EXPAND_PROGRAM,
        GKCD_EXPAND_PROGRAM);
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

        std::string expression = expand_dots(argv[1]);

        std::string product;
        if (!expression.empty() && expression[0] == '/') {
            product = expression;
        } else {
            auto sep = expression.find('/');
            std::string symbol = (sep == std::string::npos) ? expression : expression.substr(0, sep);
            std::string rest   = (sep == std::string::npos) ? "" : expression.substr(sep);

            std::string base;
            if (symbol == "-") {
                const char* oldpwd = std::getenv("OLDPWD");
                if (!oldpwd) return 1;
                base = oldpwd;
            } else if (symbol == "~") {
                const char* home = std::getenv("HOME");
                if (!home) return 1;
                base = home;
            } else if (symbol == "^") {
                auto top = git_toplevel(db);
                if (!top) return 1;
                base = *top;
            } else {
                struct stat st_s;
                if (stat(expression.c_str(), &st_s) == 0 && S_ISDIR(st_s.st_mode)) {
                    product = expression;
                } else {
                    auto stored = db_pathway_find(db, symbol);
                    if (!stored) return 1;
                    base = expand(*stored, db);
                }
            }
            if (product.empty())
                product = collapse_slashes(base + rest);
        }

        struct stat st;
        if (stat(product.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
            return 1;

        std::puts(product.c_str());
    } catch (...) {
        return 1;
    }

    return 0;
}

#include "utils/database.h"
#include "utils/expand.h"
#include "version.h"
#include <cstdio>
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

        auto product = resolve_expression(argv[1], db);
        if (!product) return 1;

        struct stat st;
        if (stat(product->c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
            return 1;

        std::puts(product->c_str());
    } catch (...) {
        return 1;
    }

    return 0;
}

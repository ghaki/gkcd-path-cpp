#include <cstdio>
#include <memory>
#include <string>
#include <sys/stat.h>

#include "./calculate.h"
#include "../utils/database.h"
#include "../utils/expand.h"

void cli_add_calculate(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("calculate", "Expand a path lookup with an optional subpath");
    cmd->alias("calc");

    auto input = std::make_shared<std::string>();
    cmd->add_option("expression", *input,
        "Path expression; first component is matched against path lookups")->required();

    cmd->callback([&db, input] {
        const std::string s = expand_dots(*input);

        std::string result;
        if (!s.empty() && s[0] == '/') {
            result = s;
        } else {
            auto sep = s.find('/');
            std::string first = (sep == std::string::npos) ? s : s.substr(0, sep);
            std::string rest  = (sep == std::string::npos) ? "" : s.substr(sep);

            std::string base;
            if (first == "-") {
                const char* oldpwd = std::getenv("OLDPWD");
                base = oldpwd ? oldpwd : "";
            } else if (first == "~") {
                const char* home = std::getenv("HOME");
                base = home ? home : "";
            } else if (first == "^") {
                auto top = git_toplevel(db);
                base = top ? *top : "";
            } else {
                struct stat st;
                if (stat(s.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
                    result = s;
                } else {
                    auto val = db_find_lookup(db, first);
                    if (val)
                        base = expand(*val, db);
                }
            }
            if (result.empty())
                result = collapse_slashes(base.empty() ? s : base + rest);
        }

        std::printf("%s\n", result.c_str());
    });
}

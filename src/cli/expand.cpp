#include <cstdio>
#include <memory>
#include <string>
#include <sys/stat.h>

#include "./expand.h"
#include "../utils/database.h"
#include "../utils/expand.h"

void cli_add_expand(CLI::App& app, Database& db) {
    auto* cmd = app.add_subcommand("calculate", "Expand a path lookup with an optional subpath");
    cmd->alias("calc");

    auto input = std::make_shared<std::string>();
    cmd->add_option("expression", *input,
        "Path expression; first component is matched against path lookups")->required();

    cmd->callback([&db, input] {
        const std::string expression = expand_dots(*input);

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
                base = oldpwd ? oldpwd : "";
            } else if (symbol == "~") {
                const char* home = std::getenv("HOME");
                base = home ? home : "";
            } else if (symbol == "^") {
                auto top = git_toplevel(db);
                base = top ? *top : "";
            } else {
                struct stat st;
                if (stat(expression.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
                    product = expression;
                } else {
                    auto val = db_pathway_find(db, symbol);
                    if (val)
                        base = expand(*val, db);
                }
            }
            if (product.empty())
                product = collapse_slashes(base.empty() ? expression : base + rest);
        }

        std::printf("%s\n", product.c_str());
    });
}

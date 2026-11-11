/// @file
/// @brief CLI11 subcommand registration for `calculate` (alias `calc`).
#include <cstdio>
#include <memory>
#include <string>

#include "../utils/database.h"
#include "../utils/expand.h"
#include "./expand.h"

void cli_add_expand(CLI::App& app, Database& db) {
  auto* cmd = app.add_subcommand(
      "calculate", "Expand a path lookup with an optional subpath");
  cmd->alias("calc");

  auto input = std::make_shared<std::string>();
  cmd->add_option(
         "expression", *input,
         "Path expression; first component is matched against path lookups")
      ->required();

  cmd->callback([&db, input] {
    auto product = resolve_expression(*input, db);
    // Fall back to the dot-expanded input when the first component is
    // unresolvable.
    std::printf("%s\n", product
                            ? product->c_str()
                            : collapse_slashes(expand_dots(*input)).c_str());
  });
}

#pragma once
#include <optional>
#include <string>


std::optional<std::string> capture_command_stdout(const std::string &cmd);

bool mkdir_p(const std::string &dir);

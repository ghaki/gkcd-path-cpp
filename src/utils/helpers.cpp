/// @file
/// @brief Shell capture helper (capture_command_stdout) and recursive
///        directory creation helper (mkdir_p).
#include <sqlite3.h>
#include <sys/stat.h>
#include <optional>

#include "./helpers.h"

bool mkdir_p(const std::string& dir) {
  struct stat st;
  if (stat(dir.c_str(), &st) == 0)
    return S_ISDIR(st.st_mode);
  auto slash = dir.rfind('/');
  if (slash != std::string::npos && slash > 0)
    if (!mkdir_p(dir.substr(0, slash)))
      return false;
  return mkdir(dir.c_str(), 0700) == 0;
}

std::optional<std::string> capture_command_stdout(const std::string& cmd) {
  std::string redirected = cmd + " 2>/dev/null";
  FILE* pipe = popen(redirected.c_str(), "r");
  if (!pipe)
    return std::nullopt;
  char buf[512];

  std::string out;
  while (fgets(buf, sizeof(buf), pipe)) {
    out += buf;
  }
  int status = pclose(pipe);
  if (status != 0)
    return std::nullopt;
  while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) {
    out.pop_back();
  }
  return out;
}

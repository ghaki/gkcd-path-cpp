#include <cstdlib>
#include <optional>
#include <string>

#include "./expand.h"
#include "./database.h"


std::optional<std::string> git_toplevel(Database& db) {
    return run_db_command(db, "git:top");
}

static bool is_name_start(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool is_name_char(char c) {
    return is_name_start(c) || (c >= '0' && c <= '9');
}

std::string expand(const std::string& s, Database& db) {
    std::string result;
    size_t i = 0;

    while (i < s.size()) {
        // ^ — current git repository root
        if (s[i] == '^') {
            auto val = git_toplevel(db);
            result += val ? *val : "^";
            ++i;
            continue;
        }

        // %{alias} — look up in commands table
        if (s[i] == '%' && i + 1 < s.size() && s[i + 1] == '{') {
            auto close = s.find('}', i + 2);
            if (close == std::string::npos) { result += s[i++]; continue; }
            std::string alias = s.substr(i + 2, close - (i + 2));
            auto val = run_db_command(db, alias);
            result += val ? *val : s.substr(i, close - i + 1);
            i = close + 1;
            continue;
        }

        // $VAR / ${VAR} — environment variable lookup
        if (s[i] == '$') {
            ++i;
            if (i < s.size() && s[i] == '{') {
                ++i;
                auto close = s.find('}', i);
                if (close == std::string::npos) { result += "${"; continue; }
                std::string var = s.substr(i, close - i);
                i = close + 1;
                const char* val = std::getenv(var.c_str());
                if (val) result += val;
            } else {
                if (i >= s.size() || !is_name_start(s[i])) { result += '$'; continue; }
                size_t start = i;
                while (i < s.size() && is_name_char(s[i]))
                    ++i;
                std::string var = s.substr(start, i - start);
                const char* val = std::getenv(var.c_str());
                if (val) result += val;
            }
            continue;
        }

        result += s[i++];
    }

    return result;
}

std::string collapse_slashes(const std::string& s) {
    std::string result;
    size_t i = 0;
    // Preserve a leading "//" (UNC-style); collapse everything else.
    if (s.size() >= 2 && s[0] == '/' && s[1] == '/') {
        result += "//";
        i = 2;
    }
    for (; i < s.size(); ++i) {
        if (s[i] == '/' && !result.empty() && result.back() == '/')
            continue;
        result += s[i];
    }
    return result;
}

std::string expand_dots(const std::string& s) {
    std::string result;
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '.') {
            size_t start = i;
            while (i < s.size() && s[i] == '.')
                ++i;
            size_t count = i - start;
            if (count >= 3) {
                for (size_t n = 0; n < count - 1; ++n) {
                    if (n > 0) result += '/';
                    result += "..";
                }
            } else {
                result += s.substr(start, count);
            }
        } else {
            result += s[i++];
        }
    }
    return result;
}

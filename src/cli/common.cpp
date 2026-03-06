#include "cli/common.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <limits.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdlib.h>

namespace smelt {
namespace cli {

ProjectConfig::ProjectConfig()
    : name("app"), entry("src/main.smt"), build_dir("build"), cc("gcc"),
      cflags("-O2 -Wall -Wextra") {}

std::string trim(const std::string& in) {
    std::string::size_type start = 0;
    std::string::size_type end = in.size();

    while (start < in.size() && (in[start] == ' ' || in[start] == '\t' || in[start] == '\n' ||
                                 in[start] == '\r')) {
        ++start;
    }
    while (end > start &&
           (in[end - 1] == ' ' || in[end - 1] == '\t' || in[end - 1] == '\n' || in[end - 1] == '\r')) {
        --end;
    }

    return in.substr(start, end - start);
}

std::string strip_comments(const std::string& in) {
    std::string::size_type p_hash = in.find('#');
    std::string::size_type p_slash = in.find("//");
    std::string::size_type p = std::string::npos;

    if (p_hash != std::string::npos) {
        p = p_hash;
    }
    if (p_slash != std::string::npos && (p == std::string::npos || p_slash < p)) {
        p = p_slash;
    }

    if (p == std::string::npos) {
        return in;
    }
    return in.substr(0, p);
}

bool read_file(const std::string& path, std::string& out) {
    std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
    if (!in) {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

bool write_file(const std::string& path, const std::string& content) {
    std::ofstream out(path.c_str(), std::ios::out | std::ios::binary);
    if (!out) {
        return false;
    }
    out << content;
    return out.good();
}

bool path_exists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool ensure_dir(const std::string& path) {
    if (path.empty() || path == ".") {
        return true;
    }

    std::string current = (path[0] == '/') ? "/" : "";
    std::string part;
    std::string::size_type i;

    for (i = 0; i <= path.size(); ++i) {
        char ch = (i < path.size()) ? path[i] : '/';
        if (ch != '/') {
            part.push_back(ch);
            continue;
        }

        if (part.empty()) {
            continue;
        }

        if (!current.empty() && current[current.size() - 1] != '/') {
            current.push_back('/');
        }
        current += part;
        part.clear();

        struct stat st;
        if (stat(current.c_str(), &st) != 0) {
            if (mkdir(current.c_str(), 0755) != 0 && errno != EEXIST) {
                return false;
            }
        }
    }

    return true;
}

std::string dirname_of(const std::string& path) {
    std::string::size_type slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return ".";
    }
    if (slash == 0) {
        return "/";
    }
    return path.substr(0, slash);
}

std::string canonical_path(const std::string& path) {
    char buf[PATH_MAX];
    if (realpath(path.c_str(), buf)) {
        return std::string(buf);
    }
    return path;
}

std::string shell_quote(const std::string& s) {
    std::string out("'");
    std::string::size_type i;
    for (i = 0; i < s.size(); ++i) {
        if (s[i] == '\'') {
            out += "'\\''";
        } else {
            out.push_back(s[i]);
        }
    }
    out += "'";
    return out;
}

bool copy_file(const std::string& src, const std::string& dst) {
    std::ifstream in(src.c_str(), std::ios::in | std::ios::binary);
    if (!in) {
        return false;
    }
    std::string out_dir = dirname_of(dst);
    if (!ensure_dir(out_dir)) {
        return false;
    }
    std::ofstream out(dst.c_str(), std::ios::out | std::ios::binary);
    if (!out) {
        return false;
    }
    out << in.rdbuf();
    return out.good();
}

int run_shell(const std::string& cmd, bool verbose) {
    if (verbose) {
        std::cerr << "[cmd] " << cmd << "\n";
    }
    int rc = std::system(cmd.c_str());
    if (rc == -1) {
        return 1;
    }
    if (rc != 0) {
        return 1;
    }
    return 0;
}

static void set_cfg_key(ProjectConfig& cfg, const std::string& key, const std::string& val) {
    if (key == "name") {
        cfg.name = val;
    } else if (key == "entry") {
        cfg.entry = val;
    } else if (key == "build") {
        cfg.build_dir = val;
    } else if (key == "cc") {
        cfg.cc = val;
    } else if (key == "cflags") {
        cfg.cflags = val;
    }
}

static bool load_project_config_legacy(ProjectConfig& cfg, const std::string& path) {
    std::string conf;
    if (!read_file(path, conf)) {
        return false;
    }

    std::istringstream in(conf);
    std::string line;

    while (std::getline(in, line)) {
        std::string clean = trim(strip_comments(line));
        if (clean.empty()) {
            continue;
        }

        std::string::size_type eq = clean.find('=');
        if (eq == std::string::npos) {
            continue;
        }

        std::string key = trim(clean.substr(0, eq));
        std::string val = trim(clean.substr(eq + 1));
        set_cfg_key(cfg, key, val);
    }

    return true;
}

static bool load_project_config_yaml(ProjectConfig& cfg, const std::string& path) {
    std::string conf;
    if (!read_file(path, conf)) {
        return false;
    }

    std::istringstream in(conf);
    std::string line;

    while (std::getline(in, line)) {
        std::string clean = trim(strip_comments(line));
        if (clean.empty()) {
            continue;
        }

        std::string::size_type colon = clean.find(':');
        if (colon == std::string::npos) {
            continue;
        }

        std::string key = trim(clean.substr(0, colon));
        std::string val = trim(clean.substr(colon + 1));

        if (val.size() >= 2 &&
            ((val[0] == '"' && val[val.size() - 1] == '"') ||
             (val[0] == '\'' && val[val.size() - 1] == '\''))) {
            val = val.substr(1, val.size() - 2);
        }

        set_cfg_key(cfg, key, val);
    }

    return true;
}

bool load_project_config(ProjectConfig& cfg) {
    if (load_project_config_yaml(cfg, ".smelt.yml")) {
        return true;
    }
    return load_project_config_legacy(cfg, ".smeltconf");
}

unsigned long long fnv1a_64(const std::string& s) {
    const unsigned long long FNV_OFFSET = 1469598103934665603ULL;
    const unsigned long long FNV_PRIME = 1099511628211ULL;
    unsigned long long h = FNV_OFFSET;
    std::string::size_type i;
    for (i = 0; i < s.size(); ++i) {
        h ^= (unsigned long long)(unsigned char)s[i];
        h *= FNV_PRIME;
    }
    return h;
}

std::string to_hex_u64(unsigned long long v) {
    const char* hex = "0123456789abcdef";
    std::string out(16, '0');
    int i;
    for (i = 15; i >= 0; --i) {
        out[(std::string::size_type)i] = hex[(int)(v & 0xFULL)];
        v >>= 4;
    }
    return out;
}

} // namespace cli
} // namespace smelt

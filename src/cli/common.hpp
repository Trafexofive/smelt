#ifndef SMELT_CLI_COMMON_HPP
#define SMELT_CLI_COMMON_HPP

#include <string>

namespace smelt {
namespace cli {

struct ProjectConfig {
    std::string name;
    std::string entry;
    std::string build_dir;
    std::string cc;
    std::string cflags;

    ProjectConfig();
};

std::string trim(const std::string& in);
std::string strip_comments(const std::string& in);

bool read_file(const std::string& path, std::string& out);
bool write_file(const std::string& path, const std::string& content);
bool copy_file(const std::string& src, const std::string& dst);

bool path_exists(const std::string& path);
bool ensure_dir(const std::string& path);
std::string dirname_of(const std::string& path);
std::string canonical_path(const std::string& path);

std::string shell_quote(const std::string& s);
int run_shell(const std::string& cmd, bool verbose);

bool load_project_config(ProjectConfig& cfg);

unsigned long long fnv1a_64(const std::string& s);
std::string to_hex_u64(unsigned long long v);

} // namespace cli
} // namespace smelt

#endif

#ifndef SMELT_CLI_PIPELINE_HPP
#define SMELT_CLI_PIPELINE_HPP

#include <string>
#include <vector>

namespace smelt {
namespace cli {

struct FrontendOptions {
    bool use_cache;
    bool verbose;
    std::string cache_salt;

    FrontendOptions() : use_cache(true), verbose(false), cache_salt("") {}
};

std::string detect_runtime_src_dir(const std::string& argv0);

int run_frontend_pipeline(const std::string& source_path, bool emit_c, const std::string& out_c_path,
                          const FrontendOptions& opts);

int compile_c_file(const std::string& cc, const std::string& cflags, const std::string& c_path,
                   const std::string& out_path, const std::string& runtime_src_dir, bool verbose);

} // namespace cli
} // namespace smelt

#endif

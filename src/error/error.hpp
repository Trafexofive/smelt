#ifndef SMELT_ERROR_ERROR_HPP
#define SMELT_ERROR_ERROR_HPP

#include <map>
#include <string>
#include <vector>

namespace smelt {

class ErrorReporter {
public:
    ErrorReporter();

    void set_source(const std::string& file, const std::string& text);
    void error(const std::string& file, int line, int col, const std::string& msg);
    void warn(const std::string& file, int line, int col, const std::string& msg);

    bool had_error() const;

private:
    void print_with_excerpt(const char* level, const std::string& file, int line, int col,
                            const std::string& msg) const;

private:
    bool has_error_;
    std::map<std::string, std::vector<std::string> > source_lines_;
};

} // namespace smelt

#endif

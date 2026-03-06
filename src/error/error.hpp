#ifndef SMELT_ERROR_ERROR_HPP
#define SMELT_ERROR_ERROR_HPP

#include <string>

namespace smelt {

class ErrorReporter {
public:
    ErrorReporter();

    void error(const std::string& file, int line, int col, const std::string& msg);
    void warn(const std::string& file, int line, int col, const std::string& msg);

    bool had_error() const;

private:
    bool has_error_;
};

} // namespace smelt

#endif

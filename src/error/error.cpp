#include "error/error.hpp"
#include <iostream>

namespace smelt {

ErrorReporter::ErrorReporter() : has_error_(false) {}

void ErrorReporter::error(const std::string& file, int line, int col, const std::string& msg) {
    has_error_ = true;
    std::cerr << "error: " << file << ":" << line << ":" << col << ": " << msg << "\n";
}

void ErrorReporter::warn(const std::string& file, int line, int col, const std::string& msg) {
    std::cerr << "warn: " << file << ":" << line << ":" << col << ": " << msg << "\n";
}

bool ErrorReporter::had_error() const {
    return has_error_;
}

} // namespace smelt

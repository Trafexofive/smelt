#include "error/error.hpp"

#include <iostream>
#include <sstream>

namespace smelt {

ErrorReporter::ErrorReporter() : has_error_(false) {}

void ErrorReporter::set_source(const std::string& file, const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string line;

    while (std::getline(in, line)) {
        lines.push_back(line);
    }

    source_lines_[file] = lines;
}

const int MAX_ERRORS = 10;

void ErrorReporter::error(const std::string& file, int line, int col, const std::string& msg) {
    if (source_lines_.size() > MAX_ERRORS && has_error_) return; // Cap error reporting
    has_error_ = true;
    print_with_excerpt("error", file, line, col, msg);
}

void ErrorReporter::warn(const std::string& file, int line, int col, const std::string& msg) {
    print_with_excerpt("warn", file, line, col, msg);
}

bool ErrorReporter::had_error() const {
    return has_error_;
}

void ErrorReporter::print_with_excerpt(const char* level, const std::string& file, int line, int col,
                                       const std::string& msg) const {
    std::cerr << level << ": " << file << ":" << line << ":" << col << ": " << msg << "\n";

    std::map<std::string, std::vector<std::string> >::const_iterator it = source_lines_.find(file);
    if (it == source_lines_.end()) {
        return;
    }

    if (line <= 0 || line > (int)it->second.size()) {
        return;
    }

    const std::string& src = it->second[(std::vector<std::string>::size_type)(line - 1)];
    std::cerr << "    " << line << " | " << src << "\n";
    std::cerr << "      | ";

    int i;
    for (i = 1; i < col; ++i) {
        std::cerr << ' ';
    }
    std::cerr << "^\n";
}

} // namespace smelt

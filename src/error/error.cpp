#include "error/error.hpp"

#include <iostream>
#include <sstream>
#include <cstring>
#include <unistd.h>

namespace smelt {

// ANSI color codes
#define RED     "\033[31m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define BOLD    "\033[1m"
#define RESET   "\033[0m"

// Check if output is a terminal
static bool is_tty() {
    return isatty(STDERR_FILENO);
}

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
    if (has_error_) {
        static int error_count = 1;
        if (error_count++ >= MAX_ERRORS) {
            std::cerr << (is_tty() ? BOLD RED : "") << "error: " << (is_tty() ? RESET : "")
                      << "too many errors, stopping\n";
            return;
        }
    }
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
    bool tty = is_tty();
    const char* color = (strcmp(level, "error") == 0) ? (tty ? BOLD RED : "") : (tty ? BOLD YELLOW : "");
    const char* reset = tty ? RESET : "";

    std::cerr << color << level << ": " << reset
              << file << ":" << line << ":" << col << ": " << msg << "\n";

    std::map<std::string, std::vector<std::string> >::const_iterator it = source_lines_.find(file);
    if (it == source_lines_.end()) {
        return;
    }

    if (line <= 0 || line > (int)it->second.size()) {
        return;
    }

    // Show context: line before, error line, line after
    int start = (line > 1) ? line - 2 : line - 1;
    int end = (line < (int)it->second.size()) ? line : line - 1;

    // Calculate line number width for alignment
    int line_width = 1;
    int temp = end + 2;
    while (temp > 0) { temp /= 10; line_width++; }

    for (int i = start; i <= end; i++) {
        const std::string& src = it->second[(std::vector<std::string>::size_type)i];
        bool is_error_line = (i == line - 1);

        // Line number
        std::cerr << (tty ? BLUE : "") << "  ";
        for (int j = 0; j < line_width - 1; j++) std::cerr << ' ';
        std::cerr << (i + 1) << " " << (is_error_line ? ">" : "|") << (tty ? RESET : "") << " ";

        // Source line
        std::cerr << src << "\n";

        // Error marker
        if (is_error_line) {
            std::cerr << (tty ? BLUE : "") << "  ";
            for (int j = 0; j < line_width; j++) std::cerr << ' ';
            std::cerr << "| ";
            for (int j = 1; j < col; ++j) {
                std::cerr << (src.size() >= (size_t)j && src[(size_t)(j-1)] == '\t' ? '\t' : ' ');
            }
            std::cerr << (tty ? BOLD RED : "") << "^\n" << reset;
        }
    }
}

} // namespace smelt

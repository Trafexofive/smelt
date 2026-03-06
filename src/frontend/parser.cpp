#include "frontend/parser.hpp"

namespace smelt {

Parser::Parser(const std::string& file_name, const std::vector<Token>& tokens, ErrorReporter& errors)
    : file_name_(file_name), tokens_(tokens), errors_(errors), pos_(0) {}

ProgramNode* Parser::parse_program() {
    ProgramNode* program = new ProgramNode();

    if (tokens_.empty()) {
        errors_.error(file_name_, 1, 1, "empty token stream");
    }

    (void)pos_;
    return program;
}

} // namespace smelt

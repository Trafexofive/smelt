#ifndef SMELT_FRONTEND_PARSER_HPP
#define SMELT_FRONTEND_PARSER_HPP

#include <vector>
#include "core/ast.hpp"
#include "core/token.hpp"
#include "error/error.hpp"

namespace smelt {

class Parser {
public:
    Parser(const std::string& file_name, const std::vector<Token>& tokens, ErrorReporter& errors);
    ProgramNode* parse_program();

private:
    std::string file_name_;
    const std::vector<Token>& tokens_;
    ErrorReporter& errors_;
    int pos_;
};

} // namespace smelt

#endif

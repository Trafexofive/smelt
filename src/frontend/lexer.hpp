#ifndef SMELT_FRONTEND_LEXER_HPP
#define SMELT_FRONTEND_LEXER_HPP

#include <string>
#include <vector>
#include "core/token.hpp"
#include "error/error.hpp"

namespace smelt {

class Lexer {
public:
    Lexer(const std::string& file_name, const std::string& source, ErrorReporter& errors);
    std::vector<Token> tokenize();

private:
    Token make_token(TokenType type, const std::string& text, int line, int col);
    TokenType keyword_or_ident(const std::string& text) const;
    void skip_whitespace();
    char peek(int offset) const;
    char advance();
    bool at_end() const;

private:
    std::string file_name_;
    std::string source_;
    ErrorReporter& errors_;
    int pos_;
    int line_;
    int col_;
};

} // namespace smelt

#endif

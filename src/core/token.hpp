#ifndef SMELT_CORE_TOKEN_HPP
#define SMELT_CORE_TOKEN_HPP

#include <string>
#include <vector>

namespace smelt {

enum TokenType {
    TOK_EOF,
    TOK_IDENT,
    TOK_INT,
    TOK_FLOAT,
    TOK_STRING,

    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_LBRACKET,
    TOK_RBRACKET,
    TOK_COMMA,
    TOK_DOT,
    TOK_COLON,
    TOK_SEMICOLON,
    TOK_QUESTION,

    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_PERCENT,
    TOK_PLUS_PLUS,
    TOK_MINUS_MINUS,
    TOK_EQUAL,
    TOK_BANG,
    TOK_LT,
    TOK_GT,

    TOK_EQEQ,
    TOK_NEQ,
    TOK_LE,
    TOK_GE,
    TOK_ARROW,
    TOK_FAT_ARROW,

    // Range operators for for-in loops
    TOK_DOTDOT,     // ..
    TOK_DOTDOTEQ,   // ..=

    TOK_KW_IMPORT,
    TOK_KW_MODULE,
    TOK_KW_INSTANCE,
    TOK_KW_EXTERN,
    TOK_KW_RETURN,
    TOK_KW_IF,
    TOK_KW_ELSE,
    TOK_KW_FOR,
    TOK_KW_IN,
    TOK_KW_WHILE,
    TOK_KW_LOOP,
    TOK_KW_MATCH,
    TOK_KW_BREAK,
    TOK_KW_CONTINUE,
    TOK_KW_COMPTIME,
    TOK_KW_ARGS,
    TOK_KW_PRIV,
    TOK_KW_TRUE,
    TOK_KW_FALSE,
    TOK_KW_NULL,
    TOK_KW_FN,
    TOK_UNDERSCORE
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int col;

    Token();
    Token(TokenType t, const std::string& s, int ln, int cl);
};

const char* token_type_name(TokenType t);

} // namespace smelt

#endif

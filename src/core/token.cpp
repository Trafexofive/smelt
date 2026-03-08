#include "core/token.hpp"

namespace smelt {

Token::Token() : type(TOK_EOF), lexeme(""), line(1), col(1) {}

Token::Token(TokenType t, const std::string& s, int ln, int cl)
    : type(t), lexeme(s), line(ln), col(cl) {}

const char* token_type_name(TokenType t) {
    switch (t) {
        case TOK_EOF: return "EOF";
        case TOK_IDENT: return "IDENT";
        case TOK_INT: return "INT";
        case TOK_FLOAT: return "FLOAT";
        case TOK_STRING: return "STRING";
        case TOK_LPAREN: return "(";
        case TOK_RPAREN: return ")";
        case TOK_LBRACE: return "{";
        case TOK_RBRACE: return "}";
        case TOK_LBRACKET: return "[";
        case TOK_RBRACKET: return "]";
        case TOK_COMMA: return ",";
        case TOK_DOT: return ".";
        case TOK_COLON: return ":";
        case TOK_SEMICOLON: return ";";
        case TOK_QUESTION: return "?";
        case TOK_PLUS: return "+";
        case TOK_MINUS: return "-";
        case TOK_STAR: return "*";
        case TOK_SLASH: return "/";
        case TOK_PERCENT: return "%";
        case TOK_PLUS_PLUS: return "++";
        case TOK_MINUS_MINUS: return "--";
        case TOK_EQUAL: return "=";
        case TOK_BANG: return "!";
        case TOK_LT: return "<";
        case TOK_GT: return ">";
        case TOK_EQEQ: return "==";
        case TOK_NEQ: return "!=";
        case TOK_LE: return "<=";
        case TOK_GE: return ">=";
        case TOK_ARROW: return "->";
        case TOK_FAT_ARROW: return "=>";
        case TOK_DOTDOT: return "..";
        case TOK_DOTDOTEQ: return "..=";
        case TOK_KW_IMPORT: return "import";
        case TOK_KW_MODULE: return "module";
        case TOK_KW_INSTANCE: return "instance";
        case TOK_KW_EXTERN: return "extern";
        case TOK_KW_RETURN: return "return";
        case TOK_KW_IF: return "if";
        case TOK_KW_ELSE: return "else";
        case TOK_KW_FOR: return "for";
        case TOK_KW_IN: return "in";
        case TOK_KW_WHILE: return "while";
        case TOK_KW_LOOP: return "loop";
        case TOK_KW_MATCH: return "match";
        case TOK_KW_BREAK: return "break";
        case TOK_KW_CONTINUE: return "continue";
        case TOK_KW_COMPTIME: return "comptime";
        case TOK_KW_ARGS: return "args";
        case TOK_KW_PRIV: return "priv";
        case TOK_KW_TRUE: return "true";
        case TOK_KW_FALSE: return "false";
        case TOK_KW_NULL: return "null";
        case TOK_UNDERSCORE: return "_";
    }
    return "unknown";
}

} // namespace smelt

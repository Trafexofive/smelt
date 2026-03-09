#include "frontend/lexer.hpp"
#include <map>

namespace smelt {

Lexer::Lexer(const std::string &file_name, const std::string &source,
             ErrorReporter &errors)
    : file_name_(file_name), source_(source), errors_(errors), pos_(0),
      line_(1), col_(1) {
}

Token Lexer::make_token(TokenType type, const std::string &text, int line,
                        int col) {
    return Token(type, text, line, col);
}

char Lexer::peek(int offset) const {
    int p = pos_ + offset;
    if (p < 0 || p >= (int)source_.size()) {
        return '\0';
    }
    return source_[(std::string::size_type)p];
}

char Lexer::advance() {
    if (at_end()) {
        return '\0';
    }
    char c = source_[(std::string::size_type)pos_++];
    if (c == '\n') {
        ++line_;
        col_ = 1;
    } else {
        ++col_;
    }
    return c;
}

bool Lexer::at_end() const {
    return pos_ >= (int)source_.size();
}

void Lexer::skip_whitespace() {
    for (;;) {
        char c = peek(0);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
            continue;
        }
        if (c == '/' && peek(1) == '/') {
            while (!at_end() && peek(0) != '\n') {
                advance();
            }
            continue;
        }
        break;
    }
}

TokenType Lexer::keyword_or_ident(const std::string &text) const {
    static std::map<std::string, TokenType> kw;
    if (kw.empty()) {
        kw["import"] = TOK_KW_IMPORT;
        kw["module"] = TOK_KW_MODULE;
        kw["instance"] = TOK_KW_INSTANCE;
        kw["extern"] = TOK_KW_EXTERN;
        kw["return"] = TOK_KW_RETURN;
        kw["if"] = TOK_KW_IF;
        kw["else"] = TOK_KW_ELSE;
        kw["for"] = TOK_KW_FOR;
        kw["in"] = TOK_KW_IN;
        kw["while"] = TOK_KW_WHILE;
        kw["loop"] = TOK_KW_LOOP;
        kw["match"] = TOK_KW_MATCH;
        kw["break"] = TOK_KW_BREAK;
        kw["continue"] = TOK_KW_CONTINUE;
        kw["comptime"] = TOK_KW_COMPTIME;
        kw["args"] = TOK_KW_ARGS;
        kw["priv"] = TOK_KW_PRIV;
        kw["true"] = TOK_KW_TRUE;
        kw["false"] = TOK_KW_FALSE;
        kw["null"] = TOK_KW_NULL;
    }
    std::map<std::string, TokenType>::const_iterator it = kw.find(text);
    if (it != kw.end()) {
        return it->second;
    }
    return TOK_IDENT;
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> out;

    while (!at_end()) {
        skip_whitespace();
        if (at_end()) {
            break;
        }

        int start_line = line_;
        int start_col = col_;
        char c = advance();

        // Check for standalone underscore (wildcard pattern in match)
        // Only treat as underscore if it's truly standalone (followed by
        // whitespace or =>)
        if (c == '_') {
            char next = peek(0);
            if (next == ' ' || next == '\t' || next == '\n' || next == '\r' ||
                next == '=' || next == ',' || next == ')' || next == '}' ||
                next == '\0') {
                out.push_back(
                    make_token(TOK_UNDERSCORE, "_", start_line, start_col));
                continue;
            }
            // Otherwise, treat as start of identifier
            std::string text = "_";
            while (1) {
                char p = peek(0);
                if ((p >= 'a' && p <= 'z') || (p >= 'A' && p <= 'Z') ||
                    (p >= '0' && p <= '9') || p == '_') {
                    text.push_back(advance());
                } else {
                    break;
                }
            }
            out.push_back(make_token(keyword_or_ident(text), text, start_line,
                                     start_col));
            continue;
        }

        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            std::string text;
            text.push_back(c);
            while (1) {
                char p = peek(0);
                if ((p >= 'a' && p <= 'z') || (p >= 'A' && p <= 'Z') ||
                    (p >= '0' && p <= '9') || p == '_') {
                    text.push_back(advance());
                } else {
                    break;
                }
            }
            out.push_back(make_token(keyword_or_ident(text), text, start_line,
                                     start_col));
            continue;
        }

        if (c >= '0' && c <= '9') {
            std::string text;
            bool is_float = false;
            text.push_back(c);
            while (peek(0) >= '0' && peek(0) <= '9') {
                text.push_back(advance());
            }
            if (peek(0) == '.' && (peek(1) >= '0' && peek(1) <= '9')) {
                is_float = true;
                text.push_back(advance());
                while (peek(0) >= '0' && peek(0) <= '9') {
                    text.push_back(advance());
                }
            }
            out.push_back(make_token(is_float ? TOK_FLOAT : TOK_INT, text,
                                     start_line, start_col));
            continue;
        }

        if (c == '"') {
            // c is already consumed (the opening quote)
            std::string text;
            bool closed = false;
            while (!at_end()) {
                char p = peek(0);
                if (p == '\\') {
                    advance(); // consume backslash
                    // Handle escape sequences
                    if (!at_end()) {
                        char esc = advance();
                        switch (esc) {
                        case 'n':
                            text.push_back('\n');
                            break;
                        case 't':
                            text.push_back('\t');
                            break;
                        case 'r':
                            text.push_back('\r');
                            break;
                        case '\\':
                            text.push_back('\\');
                            break;
                        case '"':
                            text.push_back('"');
                            break;
                        case '/':
                            text.push_back('/');
                            break;
                        case 'b':
                            text.push_back('\b');
                            break;
                        case '0':
                            text.push_back('\0');
                            break;
                        case 'x': {
                            // Hex escape: \xNN
                            if (!at_end()) {
                                char h1 = advance();
                                char h2 = 0;
                                if (!at_end() &&
                                    ((h2 = peek(0)) >= '0' && h2 <= '9' ||
                                     (h2 >= 'a' && h2 <= 'f') ||
                                     (h2 >= 'A' && h2 <= 'F'))) {
                                    advance();
                                    int v1 = (h1 >= '0' && h1 <= '9')
                                                 ? (h1 - '0')
                                                 : ((h1 >= 'a' && h1 <= 'f')
                                                        ? (h1 - 'a' + 10)
                                                        : (h1 - 'A' + 10));
                                    int v2 = (h2 >= '0' && h2 <= '9')
                                                 ? (h2 - '0')
                                                 : ((h2 >= 'a' && h2 <= 'f')
                                                        ? (h2 - 'a' + 10)
                                                        : (h2 - 'A' + 10));
                                    text.push_back((char)(v1 * 16 + v2));
                                } else {
                                    errors_.error(file_name_, start_line,
                                                  start_col,
                                                  "invalid hex escape");
                                }
                            }
                            break;
                        }
                        default:
                            errors_.error(file_name_, start_line, start_col,
                                          "invalid escape sequence");
                            text.push_back(esc);
                        }
                    }
                } else if (p == '"') {
                    advance(); // consume closing quote
                    closed = true;
                    break;
                } else {
                    text.push_back(advance());
                }
            }
            if (!closed) {
                errors_.error(file_name_, start_line, start_col,
                              "unterminated string literal");
            }
            out.push_back(make_token(TOK_STRING, text, start_line, start_col));
            continue;
        }

        if (c == '=' && peek(0) == '=') {
            advance();
            out.push_back(make_token(TOK_EQEQ, "==", start_line, start_col));
            continue;
        }
        if (c == '!' && peek(0) == '=') {
            advance();
            out.push_back(make_token(TOK_NEQ, "!=", start_line, start_col));
            continue;
        }
        if (c == '<' && peek(0) == '=') {
            advance();
            out.push_back(make_token(TOK_LE, "<=", start_line, start_col));
            continue;
        }
        if (c == '>' && peek(0) == '=') {
            advance();
            out.push_back(make_token(TOK_GE, ">=", start_line, start_col));
            continue;
        }
        if (c == '-' && peek(0) == '>') {
            advance();
            out.push_back(make_token(TOK_ARROW, "->", start_line, start_col));
            continue;
        }
        if (c == '=' && peek(0) == '>') {
            advance();
            out.push_back(
                make_token(TOK_FAT_ARROW, "=>", start_line, start_col));
            continue;
        }
        if (c == '.' && peek(0) == '.' && peek(1) == '=') {
            advance();
            advance();
            out.push_back(
                make_token(TOK_DOTDOTEQ, "..=", start_line, start_col));
            continue;
        }
        if (c == '.' && peek(0) == '.') {
            advance();
            out.push_back(make_token(TOK_DOTDOT, "..", start_line, start_col));
            continue;
        }
        if (c == '+' && peek(0) == '+') {
            advance();
            out.push_back(
                make_token(TOK_PLUS_PLUS, "++", start_line, start_col));
            continue;
        }
        if (c == '-' && peek(0) == '-') {
            advance();
            out.push_back(
                make_token(TOK_MINUS_MINUS, "--", start_line, start_col));
            continue;
        }

        TokenType single = TOK_EOF;
        switch (c) {
        case '(':
            single = TOK_LPAREN;
            break;
        case ')':
            single = TOK_RPAREN;
            break;
        case '{':
            single = TOK_LBRACE;
            break;
        case '}':
            single = TOK_RBRACE;
            break;
        case '[':
            single = TOK_LBRACKET;
            break;
        case ']':
            single = TOK_RBRACKET;
            break;
        case ',':
            single = TOK_COMMA;
            break;
        case '.':
            single = TOK_DOT;
            break;
        case ':':
            single = TOK_COLON;
            break;
        case ';':
            single = TOK_SEMICOLON;
            break;
        case '?':
            single = TOK_QUESTION;
            break;
        case '+':
            single = TOK_PLUS;
            break;
        case '-':
            single = TOK_MINUS;
            break;
        case '*':
            single = TOK_STAR;
            break;
        case '/':
            single = TOK_SLASH;
            break;
        case '%':
            single = TOK_PERCENT;
            break;
        case '=':
            single = TOK_EQUAL;
            break;
        case '!':
            single = TOK_BANG;
            break;
        case '<':
            single = TOK_LT;
            break;
        case '>':
            single = TOK_GT;
            break;
        default:
            break;
        }

        if (single != TOK_EOF) {
            out.push_back(
                make_token(single, std::string(1, c), start_line, start_col));
        } else {
            errors_.error(file_name_, start_line, start_col,
                          "unexpected character");
        }
    }

    out.push_back(make_token(TOK_EOF, "", line_, col_));
    return out;
}

} // namespace smelt

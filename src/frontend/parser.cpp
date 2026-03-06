#include "frontend/parser.hpp"

namespace smelt {

Parser::Parser(const std::string& file_name, const std::vector<Token>& tokens, ErrorReporter& errors)
    : file_name_(file_name), tokens_(tokens), errors_(errors), pos_(0), panic_(false) {}

ProgramNode* Parser::parse_program() {
    ProgramNode* program = new ProgramNode();

    while (!at_end()) {
        if (!parse_top_level()) {
            break;
        }
    }

    return program;
}

bool Parser::parse_top_level() {
    if (check(TOK_EOF)) {
        return true;
    }

    if (match(TOK_KW_IMPORT)) {
        return parse_import_decl();
    }
    if (match(TOK_KW_MODULE)) {
        return parse_module_decl();
    }
    if (match(TOK_KW_INSTANCE)) {
        return parse_instance_decl();
    }
    if (match(TOK_KW_EXTERN)) {
        return parse_extern_block();
    }
    if (match(TOK_KW_COMPTIME)) {
        return parse_comptime_decl();
    }
    if (match(TOK_KW_ARGS)) {
        return parse_args_block();
    }

    if (is_type_start()) {
        int save = pos_;
        if (!parse_type()) {
            return false;
        }

        if (check(TOK_IDENT) || check(TOK_PLUS) || check(TOK_MINUS) || check(TOK_STAR) ||
            check(TOK_SLASH) || check(TOK_PERCENT)) {
            Token name_tok = advance();
            if (check(TOK_LT)) {
                if (!parse_generic_params()) {
                    return false;
                }
            }
            if (check(TOK_LPAREN)) {
                return parse_func_decl_after_type_and_name(name_tok, false);
            }
        }

        pos_ = save;
    }

    return parse_statement();
}

bool Parser::parse_statement() {
    if (match(TOK_KW_IF)) {
        return parse_if_stmt();
    }
    if (match(TOK_KW_WHILE)) {
        return parse_while_stmt();
    }
    if (match(TOK_KW_FOR)) {
        return parse_for_stmt();
    }
    if (match(TOK_KW_LOOP)) {
        return parse_loop_stmt();
    }
    if (match(TOK_KW_MATCH)) {
        return parse_match_stmt();
    }
    if (match(TOK_KW_RETURN)) {
        return parse_return_stmt();
    }
    if (match(TOK_KW_BREAK)) {
        return parse_break_stmt();
    }
    if (match(TOK_KW_CONTINUE)) {
        return parse_continue_stmt();
    }
    if (match(TOK_LBRACE)) {
        return parse_block();
    }

    return parse_var_or_expr_stmt();
}

bool Parser::parse_import_decl() {
    if (!consume(TOK_IDENT, "expected module path after 'import'")) {
        return false;
    }
    while (match(TOK_DOT)) {
        if (match(TOK_STAR)) {
            break;
        }
        if (!consume(TOK_IDENT, "expected identifier after '.' in module path")) {
            return false;
        }
    }

    if (check(TOK_IDENT) && is_ident_lexeme(peek(), "as")) {
        advance();
        if (!consume(TOK_IDENT, "expected alias after 'as'")) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_module_decl() {
    if (!consume(TOK_IDENT, "expected module path after 'module'")) {
        return false;
    }
    while (match(TOK_DOT)) {
        if (!consume(TOK_IDENT, "expected identifier after '.' in module path")) {
            return false;
        }
    }
    return true;
}

bool Parser::parse_extern_block() {
    if (!consume(TOK_STRING, "expected header string after extern")) {
        return false;
    }
    if (!consume(TOK_LBRACE, "expected '{' after extern header")) {
        return false;
    }

    while (!check(TOK_RBRACE) && !at_end()) {
        if (!parse_type()) {
            return false;
        }
        if (!consume(TOK_IDENT, "expected extern symbol name")) {
            return false;
        }
        if (!consume(TOK_LPAREN, "expected '(' after extern symbol name")) {
            return false;
        }
        if (!check(TOK_RPAREN)) {
            if (!parse_param_list()) {
                return false;
            }
        }
        if (!consume(TOK_RPAREN, "expected ')' in extern signature")) {
            return false;
        }
    }

    return consume(TOK_RBRACE, "expected '}' after extern block");
}

bool Parser::parse_instance_decl() {
    if (!consume(TOK_IDENT, "expected instance name")) {
        return false;
    }

    if (check(TOK_LT)) {
        if (!parse_generic_params()) {
            return false;
        }
    }

    if (!consume(TOK_LBRACE, "expected '{' after instance declaration")) {
        return false;
    }

    while (!check(TOK_RBRACE) && !at_end()) {
        if (!parse_member_decl()) {
            return false;
        }
    }

    return consume(TOK_RBRACE, "expected '}' after instance body");
}

bool Parser::parse_member_decl() {
    if (match(TOK_KW_PRIV)) {
    }

    if (!parse_type()) {
        return false;
    }

    if (!(check(TOK_IDENT) || check(TOK_PLUS) || check(TOK_MINUS) || check(TOK_STAR) ||
          check(TOK_SLASH) || check(TOK_PERCENT))) {
        error_here(peek(), "expected member name");
        return false;
    }

    Token name_tok = advance();

    if (check(TOK_LT)) {
        if (!parse_generic_params()) {
            return false;
        }
    }

    if (check(TOK_LPAREN)) {
        return parse_func_decl_after_type_and_name(name_tok, true);
    }

    return true;
}

bool Parser::parse_comptime_decl() {
    if (check(TOK_LBRACE)) {
        advance();
        return parse_block();
    }

    if (is_type_start()) {
        if (!parse_type()) {
            return false;
        }
        if (!(check(TOK_IDENT) || check(TOK_PLUS) || check(TOK_MINUS) || check(TOK_STAR) ||
              check(TOK_SLASH) || check(TOK_PERCENT))) {
            error_here(peek(), "expected function name in comptime declaration");
            return false;
        }
        Token name_tok = advance();
        return parse_func_decl_after_type_and_name(name_tok, false);
    }

    error_here(peek(), "expected '{' or function declaration after 'comptime'");
    return false;
}

bool Parser::parse_args_block() {
    if (!consume(TOK_LBRACE, "expected '{' after args")) {
        return false;
    }

    while (!check(TOK_RBRACE) && !at_end()) {
        if (!parse_type()) {
            return false;
        }
        if (!consume(TOK_IDENT, "expected argument field name")) {
            return false;
        }
        if (match(TOK_EQUAL)) {
            if (!parse_expression()) {
                return false;
            }
        }
    }

    return consume(TOK_RBRACE, "expected '}' after args block");
}

bool Parser::parse_var_or_expr_stmt() {
    if (is_type_start()) {
        int save = pos_;
        if (parse_type() && check(TOK_IDENT)) {
            advance();
            if (check(TOK_EQUAL) || check(TOK_COMMA)) {
                if (match(TOK_EQUAL)) {
                    return parse_expression();
                }
                while (match(TOK_COMMA)) {
                    if (!consume(TOK_IDENT, "expected identifier in multi-variable declaration")) {
                        return false;
                    }
                }
                if (!consume(TOK_EQUAL, "expected '=' in multi-variable declaration")) {
                    return false;
                }
                if (!parse_expression()) {
                    return false;
                }
                while (match(TOK_COMMA)) {
                    if (!parse_expression()) {
                        return false;
                    }
                }
                return true;
            }
        }
        pos_ = save;
    }

    return parse_expression();
}

bool Parser::parse_return_stmt() {
    if (check(TOK_RBRACE) || check(TOK_EOF)) {
        return true;
    }

    if (!parse_expression()) {
        return false;
    }
    while (match(TOK_COMMA)) {
        if (!parse_expression()) {
            return false;
        }
    }
    return true;
}

bool Parser::parse_if_stmt() {
    if (!parse_expression()) {
        return false;
    }
    if (!consume(TOK_LBRACE, "expected '{' after if condition")) {
        return false;
    }
    if (!parse_block()) {
        return false;
    }

    while (match(TOK_KW_ELSE)) {
        if (match(TOK_KW_IF)) {
            if (!parse_expression()) {
                return false;
            }
            if (!consume(TOK_LBRACE, "expected '{' after else-if condition")) {
                return false;
            }
            if (!parse_block()) {
                return false;
            }
        } else {
            if (!consume(TOK_LBRACE, "expected '{' after else")) {
                return false;
            }
            return parse_block();
        }
    }

    return true;
}

bool Parser::parse_while_stmt() {
    if (!parse_expression()) {
        return false;
    }
    if (!consume(TOK_LBRACE, "expected '{' after while condition")) {
        return false;
    }
    return parse_block();
}

bool Parser::parse_for_stmt() {
    if (!consume(TOK_IDENT, "expected for-loop identifier")) {
        return false;
    }

    if (match(TOK_EQUAL)) {
        if (!parse_expression()) {
            return false;
        }
        if (!consume(TOK_SEMICOLON, "expected ';' in classic for-loop")) {
            return false;
        }
        if (!parse_expression()) {
            return false;
        }
        if (!consume(TOK_SEMICOLON, "expected ';' in classic for-loop")) {
            return false;
        }
        if (!parse_expression()) {
            return false;
        }
    } else if (match(TOK_COMMA)) {
        if (!consume(TOK_IDENT, "expected second loop identifier after ','")) {
            return false;
        }
        if (!(check(TOK_IDENT) && is_ident_lexeme(peek(), "in"))) {
            error_here(peek(), "expected 'in' in iterator for-loop");
            return false;
        }
        advance();
        if (!parse_expression()) {
            return false;
        }
    } else {
        if (!(check(TOK_IDENT) && is_ident_lexeme(peek(), "in"))) {
            error_here(peek(), "expected '=' or 'in' in for-loop");
            return false;
        }
        advance();
        if (!parse_expression()) {
            return false;
        }
    }

    if (!consume(TOK_LBRACE, "expected '{' after for-loop header")) {
        return false;
    }
    return parse_block();
}

bool Parser::parse_loop_stmt() {
    if (!consume(TOK_LBRACE, "expected '{' after loop")) {
        return false;
    }
    return parse_block();
}

bool Parser::parse_match_stmt() {
    if (!parse_expression()) {
        return false;
    }
    if (!consume(TOK_LBRACE, "expected '{' after match expression")) {
        return false;
    }

    while (!check(TOK_RBRACE) && !at_end()) {
        if (!parse_match_pattern()) {
            return false;
        }

        if (!consume(TOK_EQUAL, "expected '=>' in match arm")) {
            return false;
        }
        if (!consume(TOK_GT, "expected '=>' in match arm")) {
            return false;
        }

        if (match(TOK_LBRACE)) {
            if (!parse_block()) {
                return false;
            }
        } else {
            if (!parse_expression()) {
                return false;
            }
        }
    }

    return consume(TOK_RBRACE, "expected '}' after match statement");
}

bool Parser::parse_break_stmt() {
    if (check(TOK_IDENT)) {
        advance();
    }
    return true;
}

bool Parser::parse_continue_stmt() {
    if (check(TOK_IDENT)) {
        advance();
    }
    return true;
}

bool Parser::parse_func_decl_after_type_and_name(const Token&, bool allow_body_optional) {
    if (!consume(TOK_LPAREN, "expected '(' after function name")) {
        return false;
    }

    if (!check(TOK_RPAREN)) {
        if (!parse_param_list()) {
            return false;
        }
    }

    if (!consume(TOK_RPAREN, "expected ')' after parameter list")) {
        return false;
    }

    if (allow_body_optional && !check(TOK_LBRACE)) {
        return true;
    }

    if (!consume(TOK_LBRACE, "expected '{' after function signature")) {
        return false;
    }

    return parse_block();
}

bool Parser::parse_type() {
    if (match(TOK_STAR)) {
    }

    if (!consume(TOK_IDENT, "expected type name")) {
        return false;
    }

    if (check(TOK_LT)) {
        if (!parse_generic_params()) {
            return false;
        }
    }

    return parse_type_suffixes();
}

bool Parser::parse_type_suffixes() {
    for (;;) {
        if (match(TOK_QUESTION) || match(TOK_STAR)) {
            continue;
        }

        if (match(TOK_LBRACKET)) {
            if (check(TOK_INT)) {
                advance();
            }
            if (!consume(TOK_RBRACKET, "expected ']' in array type")) {
                return false;
            }
            continue;
        }

        break;
    }
    return true;
}

bool Parser::parse_generic_params() {
    if (!consume(TOK_LT, "expected '<' in generic parameter list")) {
        return false;
    }

    if (!parse_type()) {
        return false;
    }

    while (match(TOK_COMMA)) {
        if (!parse_type()) {
            return false;
        }
    }

    return consume(TOK_GT, "expected '>' in generic parameter list");
}

bool Parser::parse_param_list() {
    if (!parse_type()) {
        return false;
    }

    if (check(TOK_IDENT)) {
        advance();
        if (match(TOK_EQUAL)) {
            if (!parse_expression()) {
                return false;
            }
        }
    }

    while (match(TOK_COMMA)) {
        if (!parse_type()) {
            return false;
        }
        if (check(TOK_IDENT)) {
            advance();
            if (match(TOK_EQUAL)) {
                if (!parse_expression()) {
                    return false;
                }
            }
        }
    }

    return true;
}

bool Parser::parse_expression() {
    return parse_assignment();
}

bool Parser::parse_assignment() {
    if (!parse_logic_or()) {
        return false;
    }

    while (!at_end()) {
        if (match(TOK_EQUAL)) {
            if (!parse_expression()) {
                return false;
            }
            continue;
        }

        if ((check(TOK_PLUS) || check(TOK_MINUS) || check(TOK_STAR) || check(TOK_SLASH) ||
             check(TOK_PERCENT)) && check_next(TOK_EQUAL)) {
            advance();
            advance();
            if (!parse_expression()) {
                return false;
            }
            continue;
        }
        break;
    }

    return true;
}

bool Parser::parse_logic_or() {
    if (!parse_logic_and()) {
        return false;
    }

    while (check(TOK_IDENT) && is_ident_lexeme(peek(), "or")) {
        advance();
        if (!parse_logic_and()) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_logic_and() {
    if (!parse_equality()) {
        return false;
    }

    while (check(TOK_IDENT) && is_ident_lexeme(peek(), "and")) {
        advance();
        if (!parse_equality()) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_equality() {
    if (!parse_comparison()) {
        return false;
    }

    while (match(TOK_EQEQ) || match(TOK_NEQ)) {
        if (!parse_comparison()) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_comparison() {
    if (!parse_term()) {
        return false;
    }

    while (match(TOK_LT) || match(TOK_LE) || match(TOK_GT) || match(TOK_GE)) {
        if (!parse_term()) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_term() {
    if (!parse_factor()) {
        return false;
    }

    while (match(TOK_PLUS) || match(TOK_MINUS)) {
        if (!parse_factor()) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_factor() {
    if (!parse_unary()) {
        return false;
    }

    while (match(TOK_STAR) || match(TOK_SLASH) || match(TOK_PERCENT)) {
        if (!parse_unary()) {
            return false;
        }
    }

    return true;
}

bool Parser::parse_unary() {
    if (match(TOK_BANG) || match(TOK_MINUS) || match(TOK_STAR)) {
        return parse_unary();
    }
    return parse_postfix();
}

bool Parser::parse_postfix() {
    if (!parse_primary()) {
        return false;
    }

    while (!at_end()) {
        if (check(TOK_LT) && looks_like_generic_args()) {
            if (!parse_generic_params()) {
                return false;
            }
            continue;
        }

        if (match(TOK_LPAREN)) {
            if (!check(TOK_RPAREN)) {
                if (!parse_expression()) {
                    return false;
                }
                while (match(TOK_COMMA)) {
                    if (!parse_expression()) {
                        return false;
                    }
                }
            }
            if (!consume(TOK_RPAREN, "expected ')' after call arguments")) {
                return false;
            }
            continue;
        }

        if (match(TOK_DOT)) {
            if (!consume(TOK_IDENT, "expected identifier after '.'")) {
                return false;
            }
            continue;
        }

        if (match(TOK_LBRACKET)) {
            if (!parse_expression()) {
                return false;
            }
            if (!consume(TOK_RBRACKET, "expected ']' after index expression")) {
                return false;
            }
            continue;
        }

        if ((check(TOK_PLUS) && check_next(TOK_PLUS)) || (check(TOK_MINUS) && check_next(TOK_MINUS))) {
            advance();
            advance();
            continue;
        }

        break;
    }

    return true;
}

bool Parser::parse_primary() {
    if (is_literal(peek())) {
        advance();
        return true;
    }

    if (check(TOK_IDENT) || check(TOK_KW_ARGS)) {
        advance();
        return true;
    }

    if (match(TOK_LPAREN)) {
        int save = pos_;
        pos_ = save - 1;
        if (parse_lambda()) {
            return true;
        }
        pos_ = save;

        if (!parse_expression()) {
            return false;
        }
        return consume(TOK_RPAREN, "expected ')' after grouped expression");
    }

    if (match(TOK_LBRACKET)) {
        if (!check(TOK_RBRACKET)) {
            if (!parse_expression()) {
                return false;
            }
            while (match(TOK_COMMA)) {
                if (!parse_expression()) {
                    return false;
                }
            }
        }
        return consume(TOK_RBRACKET, "expected ']' after array literal");
    }

    if (match(TOK_LBRACE)) {
        if (!check(TOK_RBRACE)) {
            if (!consume(TOK_IDENT, "expected key in map/object literal")) {
                return false;
            }
            if (!consume(TOK_COLON, "expected ':' after key")) {
                return false;
            }
            if (!parse_expression()) {
                return false;
            }
            while (match(TOK_COMMA)) {
                if (!consume(TOK_IDENT, "expected key in map/object literal")) {
                    return false;
                }
                if (!consume(TOK_COLON, "expected ':' after key")) {
                    return false;
                }
                if (!parse_expression()) {
                    return false;
                }
            }
        }
        return consume(TOK_RBRACE, "expected '}' after map/object literal");
    }

    error_here(peek(), "expected expression");
    return false;
}

bool Parser::parse_lambda() {
    if (!consume(TOK_LPAREN, "expected '(' at lambda start")) {
        return false;
    }

    if (!check(TOK_RPAREN)) {
        if (!parse_param_list()) {
            return false;
        }
    }

    if (!consume(TOK_RPAREN, "expected ')' in lambda")) {
        return false;
    }

    if (!consume(TOK_ARROW, "expected '->' in lambda")) {
        return false;
    }

    if (match(TOK_LBRACE)) {
        return parse_block();
    }

    return parse_expression();
}

bool Parser::parse_match_pattern() {
    if (check(TOK_IDENT) && is_ident_lexeme(peek(), "_")) {
        advance();
        return true;
    }

    if (!parse_logic_or()) {
        return false;
    }

    if (check(TOK_DOT) && check_n(TOK_DOT, 1)) {
        advance();
        advance();
        if (match(TOK_EQUAL)) {
        }
        if (!parse_logic_or()) {
            return false;
        }
    }

    while (match(TOK_COMMA)) {
        if (!parse_logic_or()) {
            return false;
        }
    }

    return true;
}

bool Parser::looks_like_generic_args() const {
    if (!check(TOK_LT)) {
        return false;
    }

    int depth = 0;
    int p = pos_;
    int saw_type_token = 0;

    while (p < (int)tokens_.size()) {
        const Token& t = tokens_[(std::vector<Token>::size_type)p];

        if (t.type == TOK_LT) {
            ++depth;
        } else if (t.type == TOK_GT) {
            --depth;
            if (depth == 0) {
                int n = p + 1;
                if (n >= (int)tokens_.size()) {
                    return false;
                }
                TokenType next = tokens_[(std::vector<Token>::size_type)n].type;
                return saw_type_token && (next == TOK_DOT || next == TOK_LPAREN);
            }
            if (depth < 0) {
                return false;
            }
        } else if (depth > 0) {
            if (t.type == TOK_IDENT || t.type == TOK_STAR || t.type == TOK_COMMA || t.type == TOK_QUESTION ||
                t.type == TOK_LBRACKET || t.type == TOK_RBRACKET || t.type == TOK_INT) {
                if (t.type == TOK_IDENT || t.type == TOK_STAR) {
                    saw_type_token = 1;
                }
            } else {
                return false;
            }
        }

        ++p;
    }

    return false;
}

bool Parser::parse_block() {
    while (!check(TOK_RBRACE) && !at_end()) {
        if (!parse_statement()) {
            return false;
        }
    }
    return consume(TOK_RBRACE, "expected '}' to close block");
}

bool Parser::is_type_start() const {
    if (check(TOK_STAR)) {
        return true;
    }
    if (check(TOK_IDENT)) {
        return true;
    }
    return false;
}

bool Parser::is_assignment_op(const Token& t) const {
    return t.type == TOK_EQUAL;
}

bool Parser::is_literal(const Token& t) const {
    return t.type == TOK_INT || t.type == TOK_FLOAT || t.type == TOK_STRING || t.type == TOK_KW_TRUE ||
           t.type == TOK_KW_FALSE || t.type == TOK_KW_NULL;
}

bool Parser::is_ident_lexeme(const Token& t, const char* s) const {
    return t.type == TOK_IDENT && t.lexeme == s;
}

bool Parser::match(TokenType type) {
    if (!check(type)) {
        return false;
    }
    advance();
    return true;
}

bool Parser::check(TokenType type) const {
    if (pos_ < 0 || pos_ >= (int)tokens_.size()) {
        return false;
    }
    return tokens_[(std::vector<Token>::size_type)pos_].type == type;
}

bool Parser::check_next(TokenType type) const {
    return check_n(type, 1);
}

bool Parser::check_n(TokenType type, int n) const {
    int p = pos_ + n;
    if (p < 0 || p >= (int)tokens_.size()) {
        return false;
    }
    return tokens_[(std::vector<Token>::size_type)p].type == type;
}

bool Parser::consume(TokenType type, const char* msg) {
    if (check(type)) {
        advance();
        return true;
    }
    error_here(peek(), msg);
    return false;
}

const Token& Parser::advance() {
    if (!at_end()) {
        ++pos_;
    }
    return previous();
}

const Token& Parser::peek() const {
    return tokens_[(std::vector<Token>::size_type)pos_];
}

const Token& Parser::previous() const {
    int p = pos_ - 1;
    if (p < 0) {
        p = 0;
    }
    return tokens_[(std::vector<Token>::size_type)p];
}

bool Parser::at_end() const {
    return check(TOK_EOF);
}

void Parser::error_here(const Token& t, const char* msg) {
    if (panic_) {
        return;
    }
    panic_ = true;
    errors_.error(file_name_, t.line, t.col, msg);
}

} // namespace smelt

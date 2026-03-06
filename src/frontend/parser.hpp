#ifndef SMELT_FRONTEND_PARSER_HPP
#define SMELT_FRONTEND_PARSER_HPP

#include <string>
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
    bool parse_top_level();
    bool parse_statement();
    bool parse_block();

    bool parse_import_decl();
    bool parse_module_decl();
    bool parse_extern_block();
    bool parse_instance_decl();
    bool parse_member_decl();
    bool parse_comptime_decl();
    bool parse_args_block();
    bool parse_var_or_expr_stmt();
    bool parse_return_stmt();
    bool parse_if_stmt();
    bool parse_while_stmt();
    bool parse_for_stmt();
    bool parse_loop_stmt();
    bool parse_match_stmt();
    bool parse_break_stmt();
    bool parse_continue_stmt();

    bool parse_func_decl_after_type_and_name(const Token& name_tok, bool allow_body_optional);

    bool parse_type();
    bool parse_type_suffixes();
    bool parse_generic_params();
    bool parse_param_list();

    bool parse_expression();
    bool parse_assignment();
    bool parse_logic_or();
    bool parse_logic_and();
    bool parse_equality();
    bool parse_comparison();
    bool parse_term();
    bool parse_factor();
    bool parse_unary();
    bool parse_postfix();
    bool parse_primary();
    bool parse_lambda();

    bool parse_match_pattern();
    bool looks_like_generic_args() const;

    bool is_type_start() const;
    bool is_assignment_op(const Token& t) const;
    bool is_literal(const Token& t) const;
    bool is_ident_lexeme(const Token& t, const char* s) const;

    bool match(TokenType type);
    bool check(TokenType type) const;
    bool check_next(TokenType type) const;
    bool check_n(TokenType type, int n) const;
    bool consume(TokenType type, const char* msg);
    const Token& advance();
    const Token& peek() const;
    const Token& previous() const;
    bool at_end() const;

    void error_here(const Token& t, const char* msg);

private:
    std::string file_name_;
    const std::vector<Token>& tokens_;
    ErrorReporter& errors_;
    int pos_;
    bool panic_;
};

} // namespace smelt

#endif

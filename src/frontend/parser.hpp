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
    StatementNode* parse_top_level();
    StatementNode* parse_statement();
    BlockStmt* parse_block();

    ImportDecl* parse_import_decl();
    // module_decl, extern_block, instance_decl, comptime_decl, args_block are placeholders for now returning StatementNode* or nullptr
    StatementNode* parse_module_decl();
    StatementNode* parse_extern_block();
    StatementNode* parse_instance_decl();
    StatementNode* parse_comptime_decl();
    StatementNode* parse_args_block();

    StatementNode* parse_var_or_expr_stmt();
    ReturnStmt* parse_return_stmt();
    IfStmt* parse_if_stmt();
    WhileStmt* parse_while_stmt();
    
    // For now, map these to StatementNode* or specific types if we have them
    StatementNode* parse_for_stmt();
    StatementNode* parse_loop_stmt();
    StatementNode* parse_match_stmt();
    StatementNode* parse_break_stmt();
    StatementNode* parse_continue_stmt();

    // Helper for function parsing
    FuncDecl* parse_func_decl_after_type_and_name(const Token& name_tok, const std::string& type_name, bool allow_body_optional);

    // Type parsing returns string representation for now
    std::string parse_type();
    // parse_type_suffixes modifies the string
    void parse_type_suffixes(std::string& base_type);
    
    // Generic params just consumed for now
    bool parse_generic_params();
    
    std::vector<FuncParam> parse_param_list();

    Expr* parse_expression();
    Expr* parse_assignment();
    Expr* parse_logic_or();
    Expr* parse_logic_and();
    Expr* parse_equality();
    Expr* parse_comparison();
    Expr* parse_term();
    Expr* parse_factor();
    Expr* parse_unary();
    Expr* parse_postfix();
    Expr* parse_primary();
    Expr* parse_lambda();

    // Helper for member parsing
    StatementNode* parse_member_decl();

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

    // Helper to synchronize after error
    void synchronize();

    // Scope tracking for variable declarations
    void push_scope();
    void pop_scope();
    void declare_var(const std::string& name);
    bool is_var_declared(const std::string& name) const;

private:
    std::string file_name_;
    const std::vector<Token>& tokens_;
    ErrorReporter& errors_;
    int pos_;
    bool panic_;
    std::vector<std::vector<std::string> > scopes_;
};

} // namespace smelt

#endif

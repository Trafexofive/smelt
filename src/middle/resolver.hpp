#ifndef SMELT_MIDDLE_RESOLVER_HPP
#define SMELT_MIDDLE_RESOLVER_HPP

#include "core/ast.hpp"
#include "error/error.hpp"
#include <map>
#include <string>

namespace smelt {

class Resolver : public Visitor {
public:
    struct Metadata {
        std::map<std::string, std::string> var_types;
        std::string return_expr;
    };

    Resolver(ErrorReporter& errors);
    bool resolve(ProgramNode* program, const std::string& source);
    const Metadata& metadata() const;

    // Visitor implementation
    virtual void visit_program(ProgramNode& node);
    virtual void visit_literal_expr(LiteralExpr& node);
    virtual void visit_variable_expr(VariableExpr& node);
    virtual void visit_binary_expr(BinaryExpr& node);
    virtual void visit_unary_expr(UnaryExpr& node);
    virtual void visit_call_expr(CallExpr& node);
    virtual void visit_array_literal_expr(ArrayLiteralExpr& node);
    virtual void visit_map_literal_expr(MapLiteralExpr& node);
    virtual void visit_lambda_expr(LambdaExpr& node);
    virtual void visit_block_stmt(BlockStmt& node);
    virtual void visit_expr_stmt(ExprStmt& node);
    virtual void visit_return_stmt(ReturnStmt& node);
    virtual void visit_var_decl(VarDecl& node);
    virtual void visit_const_decl(ConstDecl& node);
    virtual void visit_if_stmt(IfStmt& node);
    virtual void visit_while_stmt(WhileStmt& node);
    virtual void visit_for_stmt(ForStmt& node);
    virtual void visit_break_stmt(BreakStmt& node);
    virtual void visit_continue_stmt(ContinueStmt& node);
    virtual void visit_import_decl(ImportDecl& node);
    virtual void visit_instance_decl(InstanceDecl& node);
    virtual void visit_member_expr(MemberExpr& node);
    virtual void visit_func_decl(FuncDecl& node);
    virtual void visit_args_decl(ArgsDecl& node);
    virtual void visit_extern_block(ExternBlock& node);
    virtual void visit_match_stmt(MatchStmt& node);

private:
    ErrorReporter& errors_;
    Metadata metadata_;
};

} // namespace smelt

#endif

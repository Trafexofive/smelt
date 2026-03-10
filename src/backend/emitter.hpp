#ifndef SMELT_BACKEND_EMITTER_HPP
#define SMELT_BACKEND_EMITTER_HPP

#include <string>
#include <vector>
#include <set>
#include <map>
#include <fstream>
#include "core/ast.hpp"
#include "error/error.hpp"
#include "middle/resolver.hpp"

namespace smelt {

class Emitter : public Visitor {
public:
    Emitter(ErrorReporter& errors);
    bool emit_c(ProgramNode* program, const std::string& out_path, const std::string& entry_source,
                const smelt::Resolver::Metadata& metadata);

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
    void indent();
    std::string to_c_type(const std::string& type_name);
    std::string get_expr_type(Expr* expr);

    ErrorReporter& errors_;
    std::ofstream out_;
    int indent_level_;
    std::map<std::string, std::string> var_types_;
    std::map<std::string, std::string> func_types_;
    std::set<std::string> instance_types_;
    std::map<std::string, std::vector<std::string> > instance_fields_;  // Instance name -> field names
    std::set<std::string> imported_modules_;
    std::set<std::string> extern_headers_;
    bool in_main_;
    bool has_args_;
    std::set<std::string> args_field_names_;
    std::map<std::string, std::string> args_field_types_;

    // Track function return type for struct returns
    std::string current_return_type_;
    bool returns_instance_;
};

} // namespace smelt

#endif

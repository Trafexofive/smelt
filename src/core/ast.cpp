#include "core/ast.hpp"

namespace smelt {

ProgramNode::~ProgramNode() {
    for (size_t i = 0; i < statements.size(); ++i) {
        if (statements[i]) {
            delete statements[i];
        }
    }
}

void ProgramNode::accept(Visitor& v) {
    v.visit_program(*this);
}

void LiteralExpr::accept(Visitor& v) {
    v.visit_literal_expr(*this);
}

void VariableExpr::accept(Visitor& v) {
    v.visit_variable_expr(*this);
}

BinaryExpr::~BinaryExpr() {
    delete left;
    delete right;
}

void BinaryExpr::accept(Visitor& v) {
    v.visit_binary_expr(*this);
}

UnaryExpr::~UnaryExpr() {
    delete right;
}

void UnaryExpr::accept(Visitor& v) {
    v.visit_unary_expr(*this);
}

CallExpr::~CallExpr() {
    delete callee;
    for (size_t i = 0; i < args.size(); ++i) {
        delete args[i];
    }
}

void CallExpr::accept(Visitor& v) {
    v.visit_call_expr(*this);
}

void ArrayLiteralExpr::accept(Visitor& v) {
    v.visit_array_literal_expr(*this);
}

void MapLiteralExpr::accept(Visitor& v) {
    v.visit_map_literal_expr(*this);
}

void LambdaExpr::accept(Visitor& v) {
    v.visit_lambda_expr(*this);
}

BlockStmt::~BlockStmt() {
    for (size_t i = 0; i < statements.size(); ++i) {
        delete statements[i];
    }
}

void BlockStmt::accept(Visitor& v) {
    v.visit_block_stmt(*this);
}

ExprStmt::~ExprStmt() {
    delete expression;
}

void ExprStmt::accept(Visitor& v) {
    v.visit_expr_stmt(*this);
}

ReturnStmt::~ReturnStmt() {
    delete value;
}

void ReturnStmt::accept(Visitor& v) {
    v.visit_return_stmt(*this);
}

VarDecl::~VarDecl() {
    delete initializer;
}

void VarDecl::accept(Visitor& v) {
    v.visit_var_decl(*this);
}

ConstDecl::~ConstDecl() {
    delete value;
}

void ConstDecl::accept(Visitor& v) {
    v.visit_const_decl(*this);
}

IfStmt::~IfStmt() {
    delete condition;
    delete then_branch;
    delete else_branch;
}

void IfStmt::accept(Visitor& v) {
    v.visit_if_stmt(*this);
}

WhileStmt::~WhileStmt() {
    delete condition;
    delete body;
}

void WhileStmt::accept(Visitor& v) {
    v.visit_while_stmt(*this);
}

InstanceDecl::~InstanceDecl() {
    for (size_t i = 0; i < members.size(); ++i) {
        delete members[i];
    }
}

void InstanceDecl::accept(Visitor& v) {
    v.visit_instance_decl(*this);
}

MemberExpr::~MemberExpr() {
    delete object;
}

void MemberExpr::accept(Visitor& v) {
    v.visit_member_expr(*this);
}

ForStmt::~ForStmt() {
    delete init;
    delete condition;
    delete increment;
    delete body;
}

void ForStmt::accept(Visitor& v) {
    v.visit_for_stmt(*this);
}

void BreakStmt::accept(Visitor& v) {
    v.visit_break_stmt(*this);
}

void ContinueStmt::accept(Visitor& v) {
    v.visit_continue_stmt(*this);
}

void ImportDecl::accept(Visitor& v) {
    v.visit_import_decl(*this);
}

void ExternBlock::accept(Visitor& v) {
    v.visit_extern_block(*this);
}

FuncDecl::~FuncDecl() {
    delete body;
}

void FuncDecl::accept(Visitor& v) {
    v.visit_func_decl(*this);
}

ExternBlock::~ExternBlock() {
    for (size_t i = 0; i < extern_func_list.size(); ++i) {
        delete extern_func_list[i];
    }
}

ArgsDecl::~ArgsDecl() {
    for (size_t i = 0; i < fields.size(); ++i) {
        delete fields[i];
    }
}

void ArgsDecl::accept(Visitor& v) {
    v.visit_args_decl(*this);
}

void MatchStmt::accept(Visitor& v) {
    v.visit_match_stmt(*this);
}

} // namespace smelt

#include "middle/resolver.hpp"

namespace smelt {

Resolver::Resolver(ErrorReporter& errors) : errors_(errors) {}

bool Resolver::resolve(ProgramNode* program, const std::string& /* source */) {
    if (!program) return false;
    program->accept(*this);
    return !errors_.had_error();
}

const Resolver::Metadata& Resolver::metadata() const {
    return metadata_;
}

void Resolver::visit_program(ProgramNode& node) {
    for (size_t i = 0; i < node.statements.size(); ++i) {
        node.statements[i]->accept(*this);
    }
}

void Resolver::visit_literal_expr(LiteralExpr&) {}
void Resolver::visit_variable_expr(VariableExpr&) {}

void Resolver::visit_binary_expr(BinaryExpr& node) {
    node.left->accept(*this);
    node.right->accept(*this);
}

void Resolver::visit_unary_expr(UnaryExpr& node) {
    node.right->accept(*this);
}

void Resolver::visit_call_expr(CallExpr& node) {
    node.callee->accept(*this);
    for (size_t i = 0; i < node.args.size(); ++i) {
        node.args[i]->accept(*this);
    }
}

void Resolver::visit_array_literal_expr(ArrayLiteralExpr& node) {
    for (size_t i = 0; i < node.elements.size(); ++i) {
        node.elements[i]->accept(*this);
    }
}

void Resolver::visit_map_literal_expr(MapLiteralExpr& node) {
    for (size_t i = 0; i < node.entries.size(); ++i) {
        node.entries[i].second->accept(*this);
    }
}

void Resolver::visit_lambda_expr(LambdaExpr& node) {
    // Visit lambda body (StatementNode)
    if (node.body) node.body->accept(*this);
}

void Resolver::visit_block_stmt(BlockStmt& node) {
    for (size_t i = 0; i < node.statements.size(); ++i) {
        node.statements[i]->accept(*this);
    }
}

void Resolver::visit_expr_stmt(ExprStmt& node) {
    if (node.expression) node.expression->accept(*this);
}

void Resolver::visit_return_stmt(ReturnStmt& node) {
    if (node.value) node.value->accept(*this);
}

void Resolver::visit_var_decl(VarDecl& node) {
    if (node.initializer) node.initializer->accept(*this);
}

void Resolver::visit_const_decl(ConstDecl& node) {
    if (node.value) node.value->accept(*this);
}

void Resolver::visit_if_stmt(IfStmt& node) {
    if (node.condition) node.condition->accept(*this);
    if (node.then_branch) node.then_branch->accept(*this);
    if (node.else_branch) node.else_branch->accept(*this);
}

void Resolver::visit_while_stmt(WhileStmt& node) {
    if (node.condition) node.condition->accept(*this);
    if (node.body) node.body->accept(*this);
}

void Resolver::visit_for_stmt(ForStmt& node) {
    if (node.init) node.init->accept(*this);
    if (node.condition) node.condition->accept(*this);
    if (node.increment) node.increment->accept(*this);
    if (node.body) node.body->accept(*this);
}

void Resolver::visit_break_stmt(BreakStmt&) {}
void Resolver::visit_continue_stmt(ContinueStmt&) {}

void Resolver::visit_instance_decl(InstanceDecl& node) {
    for (size_t i = 0; i < node.members.size(); ++i) {
        node.members[i]->accept(*this);
    }
}

void Resolver::visit_member_expr(MemberExpr& node) {
    node.object->accept(*this);
}

void Resolver::visit_import_decl(ImportDecl&) {}

void Resolver::visit_func_decl(FuncDecl& node) {
    if (node.body) node.body->accept(*this);
}

void Resolver::visit_args_decl(ArgsDecl& node) {
    for (size_t i = 0; i < node.fields.size(); ++i) {
        node.fields[i]->accept(*this);
    }
}

void Resolver::visit_extern_block(ExternBlock& node) {
    // Extern declarations don't need resolution - they're C bindings
    (void)node;
}

void Resolver::visit_match_stmt(MatchStmt& node) {
    node.subject->accept(*this);
    for (size_t i = 0; i < node.arms.size(); ++i) {
        MatchArm* arm = node.arms[i];
        for (size_t j = 0; j < arm->patterns.size(); ++j) {
            arm->patterns[j]->accept(*this);
        }
        if (arm->body) arm->body->accept(*this);
    }
}

} // namespace smelt

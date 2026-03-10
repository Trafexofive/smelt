#ifndef SMELT_CORE_AST_HPP
#define SMELT_CORE_AST_HPP

#include <string>
#include <vector>
#include "core/token.hpp"

namespace smelt {

struct Visitor;
struct FuncDecl;  // Forward declaration for ExternBlock

struct Node {
    int line;
    int col;

    Node() : line(1), col(1) {}
    virtual ~Node() {}
    virtual void accept(Visitor& v) = 0;
};

// Expressions

struct Expr : Node {
    virtual ~Expr() {}
};

struct LiteralExpr : Expr {
    Token value;

    LiteralExpr(Token val) : value(val) {}
    void accept(Visitor& v);
};

struct VariableExpr : Expr {
    Token name;

    VariableExpr(Token nm) : name(nm) {}
    void accept(Visitor& v);
};

struct BinaryExpr : Expr {
    Expr* left;
    Token op;
    Expr* right;

    BinaryExpr(Expr* l, Token o, Expr* r) : left(l), op(o), right(r) {}
    ~BinaryExpr();
    void accept(Visitor& v);
};

struct UnaryExpr : Expr {
    Token op;
    Expr* right;

    UnaryExpr(Token o, Expr* r) : op(o), right(r) {}
    ~UnaryExpr();
    void accept(Visitor& v);
};

struct CallExpr : Expr {
    Expr* callee;
    std::vector<Expr*> args;
    std::vector<std::string> arg_names;  // Empty for positional args

    CallExpr(Expr* c, const std::vector<Expr*>& a, const std::vector<std::string>& names = std::vector<std::string>())
        : callee(c), args(a), arg_names(names) {}
    ~CallExpr();
    void accept(Visitor& v);
};

struct ArrayLiteralExpr : Expr {
    std::vector<Expr*> elements;

    ArrayLiteralExpr(const std::vector<Expr*>& elems) : elements(elems) {}
    ~ArrayLiteralExpr() {
        for (size_t i = 0; i < elements.size(); ++i) {
            delete elements[i];
        }
    }
    void accept(Visitor& v);
};

struct MapLiteralExpr : Expr {
    std::vector<std::pair<std::string, Expr*> > entries;  // key-value pairs

    MapLiteralExpr() {}
    ~MapLiteralExpr() {
        for (size_t i = 0; i < entries.size(); ++i) {
            delete entries[i].second;
        }
    }
    void accept(Visitor& v);
};

// Statements

struct StatementNode : Node {
    virtual ~StatementNode() {}
};

struct ProgramNode : Node {
    std::vector<StatementNode*> statements;

    ~ProgramNode();
    void accept(Visitor& v);
};

struct BlockStmt : StatementNode {
    std::vector<StatementNode*> statements;

    ~BlockStmt();
    void accept(Visitor& v);
};

struct ExprStmt : StatementNode {
    Expr* expression;

    ExprStmt(Expr* e) : expression(e) {}
    ~ExprStmt();
    void accept(Visitor& v);
};

struct ReturnStmt : StatementNode {
    Expr* value; // nullable (void return)

    ReturnStmt(Expr* v) : value(v) {}
    ~ReturnStmt();
    void accept(Visitor& v);
};

struct VarDecl : StatementNode {
    Token name;
    std::string type_name; // basic type for now
    Expr* initializer; // nullable

    VarDecl(Token n, const std::string& t, Expr* init) : name(n), type_name(t), initializer(init) {}
    ~VarDecl();
    void accept(Visitor& v);
};

struct ConstDecl : StatementNode {
    Token name;
    std::string type_name;
    Expr* value;

    ConstDecl(Token n, const std::string& t, Expr* v) : name(n), type_name(t), value(v) {}
    ~ConstDecl();
    void accept(Visitor& v);
};

struct IfStmt : StatementNode {
    Expr* condition;
    StatementNode* then_branch;
    StatementNode* else_branch; // nullable

    IfStmt(Expr* c, StatementNode* t, StatementNode* e) : condition(c), then_branch(t), else_branch(e) {}
    ~IfStmt();
    void accept(Visitor& v);
};

struct WhileStmt : StatementNode {
    Expr* condition;
    StatementNode* body;

    WhileStmt(Expr* c, StatementNode* b) : condition(c), body(b) {}
    ~WhileStmt();
    void accept(Visitor& v);
};

struct ImportDecl : StatementNode {
    std::string path;
    std::string alias; // empty if none

    ImportDecl(const std::string& p, const std::string& a) : path(p), alias(a) {}
    void accept(Visitor& v);
};

struct ExternBlock : StatementNode {
    std::string hdr;
    std::vector<FuncDecl*> extern_func_list;

    ExternBlock(const std::string& h, const std::vector<FuncDecl*>& f) : hdr(h), extern_func_list(f) {}
    ~ExternBlock() {
        for (size_t i = 0; i < extern_func_list.size(); ++i) {
            delete extern_func_list[i];
        }
    }
    void accept(Visitor& v);
};

struct FuncParam {
    std::string type_name;
    Token name;

    FuncParam() {}
    FuncParam(const std::string& t, const Token& n) : type_name(t), name(n) {}
    FuncParam(const std::string& t, const std::string& n) : type_name(t), name(Token(TOK_IDENT, n, 0, 0)) {}
};

// Lambda expression
struct LambdaExpr : Expr {
    std::vector<FuncParam> params;
    StatementNode* body;  // Can be BlockStmt or ExprStmt wrapping an expression
    std::string return_type;

    LambdaExpr(const std::vector<FuncParam>& p, StatementNode* b, const std::string& ret)
        : params(p), body(b), return_type(ret) {}
    ~LambdaExpr() {
        if (body) delete body;
    }
    void accept(Visitor& v);
};

struct InstanceDecl : StatementNode {
    Token name;
    std::vector<StatementNode*> members; // VarDecl or FuncDecl

    InstanceDecl(Token n, const std::vector<StatementNode*>& m) : name(n), members(m) {}
    ~InstanceDecl();
    void accept(Visitor& v);
};

struct MemberExpr : Expr {
    Expr* object;
    Token property; // Can be a method or field name

    MemberExpr(Expr* o, Token p) : object(o), property(p) {}
    ~MemberExpr();
    void accept(Visitor& v);
};

struct ForStmt : StatementNode {
    Token iterator; // the "i" in for i = 0; i < 10; i++ or for i in iter
    Expr* init; // nullable
    Expr* condition; // nullable
    Expr* increment; // nullable
    BlockStmt* body;

    ForStmt(Token it, Expr* i, Expr* c, Expr* inc, BlockStmt* b) 
        : iterator(it), init(i), condition(c), increment(inc), body(b) {}
    ~ForStmt();
    void accept(Visitor& v);
};

struct BreakStmt : StatementNode {
    void accept(Visitor& v);
};

struct ContinueStmt : StatementNode {
    void accept(Visitor& v);
};

struct FuncDecl : StatementNode {
    Token name;
    std::vector<FuncParam> params;
    std::string return_type;
    BlockStmt* body;

    FuncDecl(Token n, const std::vector<FuncParam>& p, const std::string& rt, BlockStmt* b)
        : name(n), params(p), return_type(rt), body(b) {}
    ~FuncDecl();
    void accept(Visitor& v);
};

struct ArgsDecl : StatementNode {
    std::vector<VarDecl*> fields;

    ArgsDecl(const std::vector<VarDecl*>& f) : fields(f) {}
    ~ArgsDecl();
    void accept(Visitor& v);
};

struct MatchArm {
    std::vector<Expr*> patterns;  // Multiple patterns for "1, 2 => ..."
    StatementNode* body;

    MatchArm(const std::vector<Expr*>& p, StatementNode* b) : patterns(p), body(b) {}
    ~MatchArm() {
        for (size_t i = 0; i < patterns.size(); ++i) {
            delete patterns[i];
        }
        delete body;
    }
};

struct MatchStmt : StatementNode {
    Expr* subject;
    std::vector<MatchArm*> arms;

    MatchStmt(Expr* s, const std::vector<MatchArm*>& a) : subject(s), arms(a) {}
    ~MatchStmt() {
        delete subject;
        for (size_t i = 0; i < arms.size(); ++i) {
            delete arms[i];
        }
    }
    void accept(Visitor& v);
};

struct Visitor {
    virtual ~Visitor() {}
    virtual void visit_program(ProgramNode& node) = 0;
    virtual void visit_literal_expr(LiteralExpr& node) = 0;
    virtual void visit_variable_expr(VariableExpr& node) = 0;
    virtual void visit_binary_expr(BinaryExpr& node) = 0;
    virtual void visit_unary_expr(UnaryExpr& node) = 0;
    virtual void visit_call_expr(CallExpr& node) = 0;
    virtual void visit_array_literal_expr(ArrayLiteralExpr& node) = 0;
    virtual void visit_map_literal_expr(MapLiteralExpr& node) = 0;
    virtual void visit_lambda_expr(LambdaExpr& node) = 0;
    virtual void visit_block_stmt(BlockStmt& node) = 0;
    virtual void visit_expr_stmt(ExprStmt& node) = 0;
    virtual void visit_return_stmt(ReturnStmt& node) = 0;
    virtual void visit_var_decl(VarDecl& node) = 0;
    virtual void visit_const_decl(ConstDecl& node) = 0;
    virtual void visit_if_stmt(IfStmt& node) = 0;
    virtual void visit_while_stmt(WhileStmt& node) = 0;
    virtual void visit_for_stmt(ForStmt& node) = 0;
    virtual void visit_break_stmt(BreakStmt& node) = 0;
    virtual void visit_continue_stmt(ContinueStmt& node) = 0;
    virtual void visit_import_decl(ImportDecl& node) = 0;
    virtual void visit_instance_decl(InstanceDecl& node) = 0;
    virtual void visit_member_expr(MemberExpr& node) = 0;
    virtual void visit_func_decl(FuncDecl& node) = 0;
    virtual void visit_args_decl(ArgsDecl& node) = 0;
    virtual void visit_extern_block(ExternBlock& node) = 0;
    virtual void visit_match_stmt(MatchStmt& node) = 0;
};

} // namespace smelt

#endif

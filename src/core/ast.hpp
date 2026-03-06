#ifndef SMELT_CORE_AST_HPP
#define SMELT_CORE_AST_HPP

#include <vector>
#include "core/token.hpp"

namespace smelt {

struct Visitor;

struct Node {
    int line;
    int col;

    Node() : line(1), col(1) {}
    virtual ~Node() {}
    virtual void accept(Visitor& v) = 0;
};

struct StatementNode : Node {
    virtual ~StatementNode() {}
};

struct ProgramNode : Node {
    std::vector<StatementNode*> statements;

    ~ProgramNode();
    void accept(Visitor& v);
};

struct Visitor {
    virtual ~Visitor() {}
    virtual void visit_program(ProgramNode& node) = 0;
};

} // namespace smelt

#endif

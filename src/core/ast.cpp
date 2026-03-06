#include "core/ast.hpp"

namespace smelt {

ProgramNode::~ProgramNode() {
    std::vector<StatementNode*>::iterator it;
    for (it = statements.begin(); it != statements.end(); ++it) {
        delete *it;
    }
}

void ProgramNode::accept(Visitor& v) {
    v.visit_program(*this);
}

} // namespace smelt

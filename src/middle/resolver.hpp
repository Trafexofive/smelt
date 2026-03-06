#ifndef SMELT_MIDDLE_RESOLVER_HPP
#define SMELT_MIDDLE_RESOLVER_HPP

#include "core/ast.hpp"
#include "error/error.hpp"

namespace smelt {

class Resolver {
public:
    Resolver(ErrorReporter& errors);
    bool resolve(ProgramNode* program);

private:
    ErrorReporter& errors_;
};

} // namespace smelt

#endif

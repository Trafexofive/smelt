#include "middle/resolver.hpp"

namespace smelt {

Resolver::Resolver(ErrorReporter& errors) : errors_(errors) {}

bool Resolver::resolve(ProgramNode* program) {
    if (!program) {
        errors_.error("<internal>", 1, 1, "resolver received null program");
        return false;
    }
    return true;
}

} // namespace smelt

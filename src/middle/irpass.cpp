#include "middle/irpass.hpp"

namespace smelt {

IRPass::IRPass(ErrorReporter& errors) : errors_(errors) {}

bool IRPass::run(ProgramNode* program) {
    if (!program) {
        errors_.error("<internal>", 1, 1, "ir pass received null program");
        return false;
    }
    return true;
}

} // namespace smelt

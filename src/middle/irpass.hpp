#ifndef SMELT_MIDDLE_IRPASS_HPP
#define SMELT_MIDDLE_IRPASS_HPP

#include "core/ast.hpp"
#include "error/error.hpp"

namespace smelt {

class IRPass {
public:
    IRPass(ErrorReporter& errors);
    bool run(ProgramNode* program);

private:
    ErrorReporter& errors_;
};

} // namespace smelt

#endif

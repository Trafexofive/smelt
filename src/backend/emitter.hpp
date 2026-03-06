#ifndef SMELT_BACKEND_EMITTER_HPP
#define SMELT_BACKEND_EMITTER_HPP

#include <string>
#include "core/ast.hpp"
#include "error/error.hpp"

namespace smelt {

class Emitter {
public:
    Emitter(ErrorReporter& errors);
    bool emit_c(ProgramNode* program, const std::string& out_path);

private:
    ErrorReporter& errors_;
};

} // namespace smelt

#endif

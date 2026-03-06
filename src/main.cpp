#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "backend/emitter.hpp"
#include "error/error.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "middle/irpass.hpp"
#include "middle/resolver.hpp"

static const char* SMELT_VERSION = "0.1.0-draft";

static void print_help() {
    std::cout
        << "usage: smelt <command> [options] [target]\n\n"
        << "commands:\n"
        << "  new      scaffold a new project\n"
        << "  build    transpile + compile\n"
        << "  run      build then execute\n"
        << "  check    typecheck only, no output\n"
        << "  emit     dump generated C, no compile\n"
        << "  clean    remove build artifacts\n";
}

static bool read_file(const std::string& path, std::string& out) {
    std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
    if (!in) {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

static int run_frontend_pipeline(const std::string& path, bool emit_c, const std::string& out_c_path) {
    smelt::ErrorReporter errors;
    std::string source;
    if (!read_file(path, source)) {
        errors.error(path, 1, 1, "could not read source file");
        return 1;
    }

    smelt::Lexer lexer(path, source, errors);
    std::vector<smelt::Token> tokens = lexer.tokenize();

    smelt::Parser parser(path, tokens, errors);
    smelt::ProgramNode* program = parser.parse_program();

    smelt::Resolver resolver(errors);
    smelt::IRPass irpass(errors);

    bool ok = resolver.resolve(program) && irpass.run(program);

    if (ok && emit_c) {
        smelt::Emitter emitter(errors);
        ok = emitter.emit_c(program, out_c_path);
    }

    delete program;

    if (errors.had_error() || !ok) {
        return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_help();
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "-h" || cmd == "--help") {
        print_help();
        return 0;
    }

    if (cmd == "-v" || cmd == "--version") {
        std::cout << "smelt " << SMELT_VERSION << "\n";
        return 0;
    }

    if (cmd == "check") {
        std::string target = (argc >= 3) ? argv[2] : "src/main.smt";
        return run_frontend_pipeline(target, false, "");
    }

    if (cmd == "emit") {
        std::string target = (argc >= 3) ? argv[2] : "src/main.smt";
        std::string out = "build/out.c";
        return run_frontend_pipeline(target, true, out);
    }

    if (cmd == "build" || cmd == "run" || cmd == "new" || cmd == "clean") {
        std::cerr << "error: command '" << cmd << "' is not implemented yet\n";
        return 1;
    }

    std::cerr << "error: unknown command '" << cmd << "'\n";
    print_help();
    return 1;
}

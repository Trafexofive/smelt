#include "cli/pipeline.hpp"

#include <set>

#include "backend/emitter.hpp"
#include "cli/common.hpp"
#include "error/error.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "middle/irpass.hpp"
#include "middle/resolver.hpp"

namespace smelt {
namespace cli {

static std::string module_path_to_rel(const std::string& module_path) {
    std::string rel = module_path;
    std::string::size_type i;
    for (i = 0; i < rel.size(); ++i) {
        if (rel[i] == '.') {
            rel[i] = '/';
        }
    }
    rel += ".smt";
    return rel;
}

static bool resolve_import_file(const std::string& from_file, const std::string& module_path,
                                std::string& out_file) {
    std::string rel = module_path_to_rel(module_path);
    std::string from_dir = dirname_of(from_file);
    std::string c1 = from_dir + "/" + rel;
    std::string c2 = "src/" + rel;
    std::string c3 = "std/" + rel;

    if (path_exists(c1)) {
        out_file = c1;
        return true;
    }
    if (path_exists(c2)) {
        out_file = c2;
        return true;
    }
    if (path_exists(c3)) {
        out_file = c3;
        return true;
    }
    return false;
}

static bool collect_transitive_sources(const std::string& entry, std::vector<std::string>& out_files,
                                       smelt::ErrorReporter& errors) {
    std::vector<std::string> stack;
    std::set<std::string> seen;
    stack.push_back(entry);

    while (!stack.empty()) {
        std::string current = stack.back();
        stack.pop_back();

        if (seen.find(current) != seen.end()) {
            continue;
        }
        seen.insert(current);
        out_files.push_back(current);

        std::string source;
        if (!read_file(current, source)) {
            errors.error(current, 1, 1, "could not read source file");
            return false;
        }

        smelt::Lexer lexer(current, source, errors);
        std::vector<smelt::Token> tokens = lexer.tokenize();

        std::vector<smelt::Token>::size_type i = 0;
        while (i < tokens.size()) {
            if (tokens[i].type != smelt::TOK_KW_IMPORT) {
                ++i;
                continue;
            }
            ++i;
            if (i >= tokens.size() || tokens[i].type != smelt::TOK_IDENT) {
                errors.error(current, tokens[i - 1].line, tokens[i - 1].col, "invalid import declaration");
                return false;
            }

            std::string module = tokens[i].lexeme;
            ++i;
            while (i + 1 < tokens.size() && tokens[i].type == smelt::TOK_DOT &&
                   tokens[i + 1].type == smelt::TOK_IDENT) {
                module += ".";
                module += tokens[i + 1].lexeme;
                i += 2;
            }

            if (i + 1 < tokens.size() && tokens[i].type == smelt::TOK_IDENT && tokens[i].lexeme == "as" &&
                tokens[i + 1].type == smelt::TOK_IDENT) {
                i += 2;
            }

            std::string imported;
            if (!resolve_import_file(current, module, imported)) {
                errors.error(current, tokens[i - 1].line, tokens[i - 1].col,
                             "unable to resolve import '" + module + "'");
                return false;
            }
            if (seen.find(imported) == seen.end()) {
                stack.push_back(imported);
            }
        }
    }

    return true;
}

std::string detect_runtime_src_dir(const std::string& argv0) {
    std::string bin_dir = dirname_of(argv0);
    std::string c1 = "src/runtime";
    std::string c2 = bin_dir + "/../src/runtime";
    std::string c3 = bin_dir + "/runtime";

    if (path_exists(c1 + "/smelt_gc.c")) {
        return c1;
    }
    if (path_exists(c2 + "/smelt_gc.c")) {
        return c2;
    }
    if (path_exists(c3 + "/smelt_gc.c")) {
        return c3;
    }
    return c1;
}

int run_frontend_pipeline(const std::string& source_path, bool emit_c, const std::string& out_c_path,
                          bool use_cache) {
    smelt::ErrorReporter errors;
    std::vector<std::string> files;
    if (!collect_transitive_sources(source_path, files, errors)) {
        return 1;
    }

    std::string cache_key_material = emit_c ? "emit|" : "check|";
    std::vector<std::string>::size_type fi;
    for (fi = 0; fi < files.size(); ++fi) {
        std::string source;
        if (!read_file(files[fi], source)) {
            errors.error(files[fi], 1, 1, "could not read source file");
            return 1;
        }
        cache_key_material += files[fi];
        cache_key_material += "|";
        cache_key_material += source;
        cache_key_material += "|";
    }

    std::string hash = to_hex_u64(fnv1a_64(cache_key_material));
    std::string cache_root = ".smeltcache";
    std::string cache_dir = cache_root + (emit_c ? "/emit" : "/check");
    std::string cache_mark = cache_dir + "/" + hash + (emit_c ? ".c" : ".ok");

    if (use_cache && path_exists(cache_mark)) {
        if (emit_c) {
            if (!copy_file(cache_mark, out_c_path)) {
                errors.error(out_c_path, 1, 1, "failed to restore generated C from cache");
                return 1;
            }
        }
        return 0;
    }

    smelt::ProgramNode* entry_program = 0;

    for (fi = 0; fi < files.size(); ++fi) {
        const std::string& file = files[fi];
        std::string source;
        if (!read_file(file, source)) {
            errors.error(file, 1, 1, "could not read source file");
            if (entry_program) {
                delete entry_program;
            }
            return 1;
        }
        errors.set_source(file, source);

        smelt::Lexer lexer(file, source, errors);
        std::vector<smelt::Token> tokens = lexer.tokenize();

        smelt::Parser parser(file, tokens, errors);
        smelt::ProgramNode* program = parser.parse_program();

        smelt::Resolver resolver(errors);
        smelt::IRPass irpass(errors);
        bool ok = resolver.resolve(program) && irpass.run(program);
        if (errors.had_error() || !ok) {
            delete program;
            if (entry_program) {
                delete entry_program;
            }
            return 1;
        }

        if (file == source_path) {
            entry_program = program;
        } else {
            delete program;
        }
    }

    if (emit_c) {
        std::string out_dir = dirname_of(out_c_path);
        if (!ensure_dir(out_dir)) {
            errors.error(out_c_path, 1, 1, "failed to create output directory");
            if (entry_program) {
                delete entry_program;
            }
            return 1;
        }

        smelt::Emitter emitter(errors);
        if (!entry_program || !emitter.emit_c(entry_program, out_c_path)) {
            if (entry_program) {
                delete entry_program;
            }
            return 1;
        }
    }

    if (entry_program) {
        delete entry_program;
    }

    if (!ensure_dir(cache_dir)) {
        return 0;
    }
    if (emit_c) {
        copy_file(out_c_path, cache_mark);
    } else {
        write_file(cache_mark, "ok\n");
    }

    return 0;
}

int compile_c_file(const std::string& cc, const std::string& cflags, const std::string& c_path,
                   const std::string& out_path, const std::string& runtime_src_dir, bool verbose) {
    std::string rt = shell_quote(runtime_src_dir);
    std::string cmd = cc + " " + cflags + " " + shell_quote(c_path) +
                      " " + rt + "/smelt_gc.c " + rt + "/smelt_str.c " + rt + "/smelt_thread.c " +
                      rt + "/smelt_channel.c -pthread -o " + shell_quote(out_path);
    return run_shell(cmd, verbose);
}

} // namespace cli
} // namespace smelt

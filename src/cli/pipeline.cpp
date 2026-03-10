#include "cli/pipeline.hpp"

#include <dirent.h>
#include <algorithm>
#include <iostream>
#include <set>
#include <map>

#include "backend/emitter.hpp"
#include "cli/common.hpp"
#include "error/error.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "middle/irpass.hpp"
#include "middle/resolver.hpp"

namespace smelt {
namespace cli {

static bool remove_dir_tree(const std::string& path, bool verbose) {
    if (!path_exists(path)) {
        return true;
    }
    std::string cmd = "rm -rf " + shell_quote(path);
    return run_shell(cmd, verbose) == 0;
}

static bool clear_cache_on_change(const std::string& cache_root, const std::string& signature,
                                  bool verbose) {
    std::string signature_path = cache_root + "/.signature";
    std::string prev;
    if (path_exists(signature_path) && read_file(signature_path, prev)) {
        prev = trim(prev);
    }
    if (!prev.empty() && prev == signature) {
        return true;
    }

    if (!remove_dir_tree(cache_root + "/emit", verbose)) {
        return false;
    }
    if (!remove_dir_tree(cache_root + "/check", verbose)) {
        return false;
    }

    if (!ensure_dir(cache_root)) {
        return false;
    }
    return write_file(signature_path, signature + "\n");
}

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

static std::string module_path_to_dir(const std::string& module_path) {
    std::string rel = module_path;
    std::string::size_type i;
    for (i = 0; i < rel.size(); ++i) {
        if (rel[i] == '.') {
            rel[i] = '/';
        }
    }
    return rel;
}

static bool is_smt_filename(const std::string& name) {
    return name.size() > 4 && name.substr(name.size() - 4) == ".smt";
}

static bool resolve_import_file(const std::string& from_file, const std::string& module_path,
                                std::string& out_file) {
    std::string rel = module_path_to_rel(module_path);
    std::string from_dir = dirname_of(from_file);
    std::string c1 = from_dir + "/" + rel;
    std::string c2 = "src/" + rel;
    std::string c3 = "std/" + rel;

    if (path_exists(c1)) {
        out_file = canonical_path(c1);
        return true;
    }
    if (path_exists(c2)) {
        out_file = canonical_path(c2);
        return true;
    }
    if (path_exists(c3)) {
        out_file = canonical_path(c3);
        return true;
    }
    return false;
}

static bool resolve_import_wildcard(const std::string& from_file, const std::string& module_prefix,
                                    std::vector<std::string>& out_files) {
    std::string rel_dir = module_path_to_dir(module_prefix);
    std::string from_dir = dirname_of(from_file);
    std::string cands[3];
    cands[0] = from_dir + "/" + rel_dir;
    cands[1] = "src/" + rel_dir;
    cands[2] = "std/" + rel_dir;

    int i;
    for (i = 0; i < 3; ++i) {
        DIR* dir = opendir(cands[i].c_str());
        if (!dir) {
            continue;
        }

        struct dirent* ent = 0;
        while ((ent = readdir(dir)) != 0) {
            std::string name = ent->d_name;
            if (name == "." || name == "..") {
                continue;
            }
            if (!is_smt_filename(name)) {
                continue;
            }
            out_files.push_back(canonical_path(cands[i] + "/" + name));
        }
        closedir(dir);
        if (!out_files.empty()) {
            std::sort(out_files.begin(), out_files.end());
            return true;
        }
    }
    return false;
}

static bool parse_imports(const std::string& file, const std::vector<smelt::Token>& tokens,
                          std::vector<std::string>& out_files, smelt::ErrorReporter& errors) {
    std::vector<smelt::Token>::size_type i = 0;
    while (i < tokens.size()) {
        if (tokens[i].type != smelt::TOK_KW_IMPORT) {
            ++i;
            continue;
        }
        ++i;
        if (i >= tokens.size() || tokens[i].type != smelt::TOK_IDENT) {
            errors.error(file, tokens[i - 1].line, tokens[i - 1].col, "invalid import declaration");
            return false;
        }

        std::string module = tokens[i].lexeme;
        ++i;
        bool wildcard = false;
        while (i + 1 < tokens.size() && tokens[i].type == smelt::TOK_DOT) {
            if (tokens[i + 1].type == smelt::TOK_IDENT) {
                module += ".";
                module += tokens[i + 1].lexeme;
                i += 2;
                continue;
            }
            if (tokens[i + 1].type == smelt::TOK_STAR) {
                wildcard = true;
                i += 2;
                break;
            }
            break;
        }

        if (i + 1 < tokens.size() && tokens[i].type == smelt::TOK_IDENT && tokens[i].lexeme == "as" &&
            tokens[i + 1].type == smelt::TOK_IDENT) {
            i += 2;
        }

        if (wildcard) {
            std::vector<std::string> many;
            if (!resolve_import_wildcard(file, module, many)) {
                errors.error(file, tokens[i - 1].line, tokens[i - 1].col,
                             "unable to resolve wildcard import '" + module + ".*'");
                return false;
            }
            out_files.insert(out_files.end(), many.begin(), many.end());
        } else {
            std::string imported;
            if (!resolve_import_file(file, module, imported)) {
                errors.error(file, tokens[i - 1].line, tokens[i - 1].col,
                             "unable to resolve import '" + module + "'");
                return false;
            }
            out_files.push_back(imported);
        }
    }
    return true;
}

static bool visit_source_graph(const std::string& file, std::map<std::string, int>& mark,
                               std::vector<std::string>& stack, std::vector<std::string>& out_files,
                               smelt::ErrorReporter& errors) {
    std::string canon_file = canonical_path(file);
    std::map<std::string, int>::iterator it = mark.find(canon_file);
    if (it != mark.end() && it->second == 2) {
        return true;
    }
    if (it != mark.end() && it->second == 1) {
        std::string cycle = canon_file;
        std::vector<std::string>::size_type i;
        for (i = 0; i < stack.size(); ++i) {
            if (stack[i] == canon_file) {
                break;
            }
        }
        for (; i < stack.size(); ++i) {
            cycle += " -> " + stack[i];
        }
        cycle += " -> " + canon_file;
        errors.error(canon_file, 1, 1, "import cycle detected: " + cycle);
        return false;
    }

    mark[canon_file] = 1;
    stack.push_back(canon_file);

    std::string source;
    if (!read_file(canon_file, source)) {
        errors.error(canon_file, 1, 1, "could not read source file");
        return false;
    }

    smelt::Lexer lexer(canon_file, source, errors);
    std::vector<smelt::Token> tokens = lexer.tokenize();
    std::vector<std::string> imports;
    if (!parse_imports(canon_file, tokens, imports, errors)) {
        return false;
    }

    std::vector<std::string>::size_type i;
    for (i = 0; i < imports.size(); ++i) {
        if (!visit_source_graph(imports[i], mark, stack, out_files, errors)) {
            return false;
        }
    }

    stack.pop_back();
    mark[canon_file] = 2;
    out_files.push_back(canon_file);
    return true;
}

static bool collect_transitive_sources(const std::string& entry, std::vector<std::string>& out_files,
                                       smelt::ErrorReporter& errors) {
    std::map<std::string, int> mark;
    std::vector<std::string> stack;
    return visit_source_graph(entry, mark, stack, out_files, errors);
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
                          const FrontendOptions& opts) {
    smelt::ErrorReporter errors;
    std::string canonical_entry = canonical_path(source_path);
    std::vector<std::string> files;
    if (!collect_transitive_sources(canonical_entry, files, errors)) {
        return 1;
    }

    std::string cache_key_material = emit_c ? "emit|" : "check|";
    cache_key_material += opts.cache_salt;
    cache_key_material += "|";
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

    if (opts.use_cache && !clear_cache_on_change(cache_root, hash, opts.verbose)) {
        errors.error(cache_root, 1, 1, "failed to reset cache after source change");
        return 1;
    }

    if (opts.use_cache && path_exists(cache_mark)) {
        if (opts.verbose) {
            std::cerr << "[cache] hit " << cache_mark << "\n";
        }
        if (emit_c) {
            if (!copy_file(cache_mark, out_c_path)) {
                errors.error(out_c_path, 1, 1, "failed to restore generated C from cache");
                return 1;
            }
        }
        return 0;
    }

    if (opts.verbose) {
        std::cerr << "[cache] miss " << cache_mark << "\n";
    }

    smelt::ProgramNode* entry_program = 0;
    std::string entry_source;
    smelt::Resolver::Metadata entry_metadata;

    // Collect all statements from imported modules
    std::vector<smelt::StatementNode*> imported_statements;

    for (fi = 0; fi < files.size(); ++fi) {
        const std::string& file = files[fi];
        std::string source;
        if (!read_file(file, source)) {
            errors.error(file, 1, 1, "could not read source file");
            if (entry_program) {
                delete entry_program;
            }
            // Clean up imported statements
            for (size_t i = 0; i < imported_statements.size(); ++i) {
                delete imported_statements[i];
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
        bool ok = resolver.resolve(program, source) && irpass.run(program);
        if (errors.had_error() || !ok) {
            delete program;
            if (entry_program) {
                delete entry_program;
            }
            // Clean up imported statements
            for (size_t i = 0; i < imported_statements.size(); ++i) {
                delete imported_statements[i];
            }
            return 1;
        }

        if (file == canonical_entry) {
            entry_program = program;
            entry_source = source;
            entry_metadata = resolver.metadata();
        } else {
            // Collect non-import statements from imported modules
            for (size_t i = 0; i < program->statements.size(); ++i) {
                smelt::StatementNode* stmt = program->statements[i];
                // Skip import and args declarations - we don't need to re-emit them
                // But we keep them so the emitter can process imports for module resolution
                if (!dynamic_cast<smelt::ArgsDecl*>(stmt)) {
                    imported_statements.push_back(stmt);
                    program->statements[i] = NULL;  // Prevent double-delete
                }
            }
            delete program;
        }
    }

    // Merge imported statements into entry program
    if (entry_program && !imported_statements.empty()) {
        // Insert imported statements at the beginning
        std::vector<smelt::StatementNode*> merged;
        merged.insert(merged.end(), imported_statements.begin(), imported_statements.end());
        merged.insert(merged.end(), entry_program->statements.begin(), entry_program->statements.end());

        // Replace entry_program statements (don't delete old ones, they're now in merged)
        entry_program->statements = merged;
        imported_statements.clear();  // Ownership transferred to entry_program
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
        if (!entry_program || !emitter.emit_c(entry_program, out_c_path, entry_source, entry_metadata)) {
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
    std::string cmd = cc + " " + cflags + " -I" + rt + " " + shell_quote(c_path) +
                      " " + rt + "/smelt_gc.c " + rt + "/smelt_str.c " + rt + "/smelt_thread.c " +
                      rt + "/smelt_channel.c " + rt + "/smelt_math.c " + rt + "/smelt_http.c " +
                      rt + "/smelt_shell.c " + rt + "/smelt_net.c " + rt + "/smelt_term.c " +
                      rt + "/smelt_os.c " + rt + "/smelt_map.c -pthread";

    // Auto-detect and link external libraries
    std::string c_source;
    if (read_file(c_path, c_source)) {
        if (c_source.find("#include <ncurses.h>") != std::string::npos ||
            c_source.find("#include <curses.h>") != std::string::npos) {
            cmd += " -lncurses";
        }
        if (c_source.find("#include <raylib.h>") != std::string::npos) {
            cmd += " -lraylib -lm -lpthread -ldl -lrt -lX11";
        }
    }

    cmd += " -o " + shell_quote(out_path);
    return run_shell(cmd, verbose);
}

} // namespace cli
} // namespace smelt

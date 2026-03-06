#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <set>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

#include "backend/emitter.hpp"
#include "error/error.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "middle/irpass.hpp"
#include "middle/resolver.hpp"

static const char* SMELT_VERSION = "0.1.0-draft";
static std::string g_runtime_src_dir = "src/runtime";

struct ProjectConfig {
    std::string name;
    std::string entry;
    std::string build_dir;
    std::string cc;
    std::string cflags;

    ProjectConfig()
        : name("app"), entry("src/main.smt"), build_dir("build"), cc("gcc"),
          cflags("-O2 -Wall -Wextra") {}
};

static std::string trim(const std::string& in) {
    std::string::size_type start = 0;
    std::string::size_type end = in.size();

    while (start < in.size() && (in[start] == ' ' || in[start] == '\t' || in[start] == '\n' ||
                                 in[start] == '\r')) {
        ++start;
    }
    while (end > start &&
           (in[end - 1] == ' ' || in[end - 1] == '\t' || in[end - 1] == '\n' || in[end - 1] == '\r')) {
        --end;
    }

    return in.substr(start, end - start);
}

static std::string strip_comments(const std::string& in) {
    std::string::size_type p_hash = in.find('#');
    std::string::size_type p_slash = in.find("//");
    std::string::size_type p = std::string::npos;

    if (p_hash != std::string::npos) {
        p = p_hash;
    }
    if (p_slash != std::string::npos && (p == std::string::npos || p_slash < p)) {
        p = p_slash;
    }

    if (p == std::string::npos) {
        return in;
    }
    return in.substr(0, p);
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

static bool write_file(const std::string& path, const std::string& content) {
    std::ofstream out(path.c_str(), std::ios::out | std::ios::binary);
    if (!out) {
        return false;
    }
    out << content;
    return out.good();
}

static bool path_exists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

static bool ensure_dir(const std::string& path) {
    if (path.empty() || path == ".") {
        return true;
    }

    std::string current = (path[0] == '/') ? "/" : "";
    std::string part;
    std::string::size_type i;

    for (i = 0; i <= path.size(); ++i) {
        char ch = (i < path.size()) ? path[i] : '/';
        if (ch != '/') {
            part.push_back(ch);
            continue;
        }

        if (part.empty()) {
            continue;
        }

        if (!current.empty() && current[current.size() - 1] != '/') {
            current.push_back('/');
        }
        current += part;
        part.clear();

        struct stat st;
        if (stat(current.c_str(), &st) != 0) {
            if (mkdir(current.c_str(), 0755) != 0 && errno != EEXIST) {
                return false;
            }
        }
    }

    return true;
}

static std::string dirname_of(const std::string& path) {
    std::string::size_type slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return ".";
    }
    if (slash == 0) {
        return "/";
    }
    return path.substr(0, slash);
}

static std::string shell_quote(const std::string& s) {
    std::string out("'");
    std::string::size_type i;
    for (i = 0; i < s.size(); ++i) {
        if (s[i] == '\'') {
            out += "'\\''";
        } else {
            out.push_back(s[i]);
        }
    }
    out += "'";
    return out;
}

static bool copy_file(const std::string& src, const std::string& dst) {
    std::ifstream in(src.c_str(), std::ios::in | std::ios::binary);
    if (!in) {
        return false;
    }
    std::string out_dir = dirname_of(dst);
    if (!ensure_dir(out_dir)) {
        return false;
    }
    std::ofstream out(dst.c_str(), std::ios::out | std::ios::binary);
    if (!out) {
        return false;
    }
    out << in.rdbuf();
    return out.good();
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

static unsigned long long fnv1a_64(const std::string& s) {
    const unsigned long long FNV_OFFSET = 1469598103934665603ULL;
    const unsigned long long FNV_PRIME = 1099511628211ULL;
    unsigned long long h = FNV_OFFSET;
    std::string::size_type i;
    for (i = 0; i < s.size(); ++i) {
        h ^= (unsigned long long)(unsigned char)s[i];
        h *= FNV_PRIME;
    }
    return h;
}

static std::string to_hex_u64(unsigned long long v) {
    const char* hex = "0123456789abcdef";
    std::string out(16, '0');
    int i;
    for (i = 15; i >= 0; --i) {
        out[(std::string::size_type)i] = hex[(int)(v & 0xFULL)];
        v >>= 4;
    }
    return out;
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
                errors.error(current, tokens[i - 1].line, tokens[i - 1].col, "unable to resolve import '" + module + "'");
                return false;
            }
            if (seen.find(imported) == seen.end()) {
                stack.push_back(imported);
            }
        }
    }

    return true;
}

static int run_shell(const std::string& cmd, bool verbose) {
    if (verbose) {
        std::cerr << "[cmd] " << cmd << "\n";
    }
    int rc = std::system(cmd.c_str());
    if (rc == -1) {
        return 1;
    }
    if (rc != 0) {
        return 1;
    }
    return 0;
}

static bool load_project_config(ProjectConfig& cfg) {
    std::string conf;
    if (!read_file(".smeltconf", conf)) {
        return false;
    }

    std::istringstream in(conf);
    std::string line;

    while (std::getline(in, line)) {
        std::string clean = trim(strip_comments(line));
        if (clean.empty()) {
            continue;
        }

        std::string::size_type eq = clean.find('=');
        if (eq == std::string::npos) {
            continue;
        }

        std::string key = trim(clean.substr(0, eq));
        std::string val = trim(clean.substr(eq + 1));

        if (key == "name") {
            cfg.name = val;
        } else if (key == "entry") {
            cfg.entry = val;
        } else if (key == "build") {
            cfg.build_dir = val;
        } else if (key == "cc") {
            cfg.cc = val;
        } else if (key == "cflags") {
            cfg.cflags = val;
        }
    }

    return true;
}

static int run_frontend_pipeline(const std::string& source_path, bool emit_c,
                                 const std::string& out_c_path, bool use_cache) {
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

static void print_help() {
    std::cout
        << "usage: smelt <command> [options] [target]\n\n"
        << "commands:\n"
        << "  new      scaffold a new project\n"
        << "  build    transpile + compile\n"
        << "  run      build then execute\n"
        << "  check    typecheck only, no output\n"
        << "  emit     dump generated C, no compile\n"
        << "  clean    remove build artifacts\n\n"
        << "build/run options:\n"
        << "  -o, --out <path>       output binary path\n"
        << "  -b, --build-dir <dir>  generated C directory\n"
        << "  -c, --cc <compiler>    C compiler\n"
        << "  --cflags <flags>       extra C compiler flags\n"
        << "  --emit-c               transpile only\n"
        << "  --no-cache             disable .smeltcache reuse\n"
        << "  --debug                debug C flags\n"
        << "  --release              release C flags\n"
        << "  --verbose              print shell commands\n\n"
        << "emit options:\n"
        << "  -o, --out <file>       write generated C file\n";
}

static int cmd_emit(int argc, char** argv, const ProjectConfig& cfg) {
    std::string target = cfg.entry;
    std::string out = cfg.build_dir + "/out.c";
    bool use_cache = true;

    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-o" || arg == "--out") {
            if (i + 1 >= argc) {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            out = argv[++i];
        } else if (arg == "--no-cache") {
            use_cache = false;
        } else if (arg.size() > 0 && arg[0] == '-') {
            std::cerr << "error: unknown option for emit: " << arg << "\n";
            return 1;
        } else {
            target = arg;
        }
    }

    return run_frontend_pipeline(target, true, out, use_cache);
}

static int cmd_check(int argc, char** argv, const ProjectConfig& cfg) {
    std::string target = cfg.entry;
    bool use_cache = true;
    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-cache") {
            use_cache = false;
        } else if (arg.size() > 0 && arg[0] == '-') {
            std::cerr << "error: unknown option for check: " << arg << "\n";
            return 1;
        } else {
            target = arg;
        }
    }
    return run_frontend_pipeline(target, false, "", use_cache);
}

static int compile_c_file(const std::string& cc, const std::string& cflags, const std::string& c_path,
                          const std::string& out_path, bool verbose) {
    std::string rt = shell_quote(g_runtime_src_dir);
    std::string cmd = cc + " " + cflags + " " + shell_quote(c_path) +
                      " " + rt + "/smelt_gc.c " + rt + "/smelt_str.c " + rt + "/smelt_thread.c " +
                      rt + "/smelt_channel.c -pthread -o " + shell_quote(out_path);
    return run_shell(cmd, verbose);
}

static int cmd_build_like(int argc, char** argv, const ProjectConfig& cfg, bool run_after_build) {
    std::string entry = cfg.entry;
    std::string build_dir = cfg.build_dir;
    std::string cc = cfg.cc;
    std::string cflags = cfg.cflags;
    std::string out_bin = build_dir + "/" + cfg.name;
    bool emit_c_only = false;
    bool verbose = false;
    bool use_cache = true;

    std::vector<std::string> run_args;
    bool after_dash_dash = false;

    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];

        if (run_after_build && arg == "--") {
            after_dash_dash = true;
            continue;
        }

        if (after_dash_dash) {
            run_args.push_back(arg);
            continue;
        }

        if (arg == "-o" || arg == "--out") {
            if (i + 1 >= argc) {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            out_bin = argv[++i];
        } else if (arg == "-b" || arg == "--build-dir") {
            if (i + 1 >= argc) {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            build_dir = argv[++i];
        } else if (arg == "-c" || arg == "--cc") {
            if (i + 1 >= argc) {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            cc = argv[++i];
        } else if (arg == "--cflags") {
            if (i + 1 >= argc) {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            cflags = argv[++i];
        } else if (arg == "--emit-c") {
            emit_c_only = true;
        } else if (arg == "--no-cache") {
            use_cache = false;
        } else if (arg == "--debug") {
            cflags = "-g -O0 -DDEBUG -Wall -Wextra";
        } else if (arg == "--release") {
            cflags = "-O3 -DNDEBUG -Wall -Wextra";
        } else if (arg == "--verbose") {
            verbose = true;
        } else if (arg.size() > 0 && arg[0] == '-') {
            std::cerr << "error: unknown option: " << arg << "\n";
            return 1;
        } else {
            entry = arg;
        }
    }

    std::string c_path = build_dir + "/out.c";

    if (!ensure_dir(build_dir)) {
        std::cerr << "error: failed to create build dir: " << build_dir << "\n";
        return 1;
    }

    if (run_frontend_pipeline(entry, true, c_path, use_cache) != 0) {
        return 1;
    }

    if (emit_c_only) {
        return 0;
    }

    std::string out_dir = dirname_of(out_bin);
    if (!ensure_dir(out_dir)) {
        std::cerr << "error: failed to create output dir: " << out_dir << "\n";
        return 1;
    }

    if (compile_c_file(cc, cflags, c_path, out_bin, verbose) != 0) {
        std::cerr << "error: C compiler failed\n";
        return 1;
    }

    if (!run_after_build) {
        return 0;
    }

    std::string run_cmd = shell_quote(out_bin);
    std::vector<std::string>::const_iterator it;
    for (it = run_args.begin(); it != run_args.end(); ++it) {
        run_cmd += " ";
        run_cmd += shell_quote(*it);
    }

    return run_shell(run_cmd, verbose);
}

static int remove_dir_recursive(const std::string& path, bool verbose) {
    if (!path_exists(path)) {
        return 0;
    }
    std::string cmd = "rm -rf " + shell_quote(path);
    return run_shell(cmd, verbose);
}

static int cmd_clean(int argc, char** argv, const ProjectConfig& cfg) {
    bool all = false;
    bool verbose = false;

    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--all") {
            all = true;
        } else if (arg == "--verbose") {
            verbose = true;
        } else {
            std::cerr << "error: unknown clean option: " << arg << "\n";
            return 1;
        }
    }

    if (remove_dir_recursive(cfg.build_dir, verbose) != 0) {
        std::cerr << "error: failed to clean " << cfg.build_dir << "\n";
        return 1;
    }

    if (all) {
        if (remove_dir_recursive(".smeltcache", verbose) != 0) {
            std::cerr << "error: failed to clean .smeltcache\n";
            return 1;
        }
    }

    return 0;
}

static int scaffold_project(const std::string& name, const std::string& type) {
    if (name.empty()) {
        std::cerr << "error: project name is required\n";
        return 1;
    }
    if (path_exists(name)) {
        std::cerr << "error: target directory already exists: " << name << "\n";
        return 1;
    }

    if (!ensure_dir(name)) {
        std::cerr << "error: failed to create project root: " << name << "\n";
        return 1;
    }

    bool is_bare = (type == "bare");
    bool is_lib = (type == "lib");
    if (!(type == "app" || is_lib || is_bare)) {
        std::cerr << "error: invalid project type: " << type << "\n";
        return 1;
    }

    std::string src_dir = name + "/src";
    std::string tests_dir = name + "/tests";
    std::string examples_dir = name + "/examples";
    std::string extern_dir = name + "/extern";
    std::string build_dir = name + "/build";

    if (is_bare) {
        if (!ensure_dir(name)) {
            return 1;
        }
    } else {
        if (!ensure_dir(src_dir) || !ensure_dir(src_dir + "/core") || !ensure_dir(src_dir + "/lib") ||
            !ensure_dir(tests_dir) || !ensure_dir(examples_dir) || !ensure_dir(extern_dir) ||
            !ensure_dir(build_dir)) {
            std::cerr << "error: failed to create project directories\n";
            return 1;
        }
    }

    std::string entry = is_bare ? "main.smt" : "src/main.smt";
    std::string main_path = name + "/" + entry;

    std::string module_name = is_lib ? "lib" : "main";
    std::string main_body;
    main_body += "module ";
    main_body += module_name;
    main_body += "\n\n";
    if (is_lib) {
        main_body += "int add(int a, int b) {\n";
        main_body += "    return a + b\n";
        main_body += "}\n";
    } else {
        main_body += "int main() {\n";
        main_body += "    print(\"hello from ";
        main_body += name;
        main_body += "\")\n";
        main_body += "    return 0\n";
        main_body += "}\n";
    }

    if (!write_file(main_path, main_body)) {
        std::cerr << "error: failed to write " << main_path << "\n";
        return 1;
    }

    std::string conf_path = name + "/.smeltconf";
    std::string conf;
    conf += "name     = ";
    conf += name;
    conf += "\nversion  = 0.1.0\nentry    = ";
    conf += entry;
    conf += "\nbuild    = build/\ncc       = gcc\ncflags   = -O2 -Wall -Wextra\nthreads  = true\n";
    conf += "gc       = boehm\nstd      = true\n";

    if (!write_file(conf_path, conf)) {
        std::cerr << "error: failed to write " << conf_path << "\n";
        return 1;
    }

    std::string readme_path = name + "/README.md";
    std::string readme = "# ";
    readme += name;
    readme += "\n\nGenerated by smelt new.\n\n";
    readme += "## Targets\n\n";
    readme += "- `make check`\n";
    readme += "- `make emit`\n";
    readme += "- `make build`\n";
    readme += "- `make run`\n";
    readme += "- `make clean`\n";
    if (!write_file(readme_path, readme)) {
        std::cerr << "error: failed to write " << readme_path << "\n";
        return 1;
    }

    std::string mk_path = name + "/Makefile";
    std::string mk;
    mk += "SMELT ?= smelt\n";
    mk += "ENTRY ?= ";
    mk += entry;
    mk += "\nBUILD_DIR ?= build\n";
    mk += "OUT ?= $(BUILD_DIR)/";
    mk += name;
    mk += "\nCC ?= gcc\n";
    mk += "CFLAGS ?= -O2 -Wall -Wextra\n";
    mk += "SMELT_FLAGS ?=\n";
    mk += "\n.PHONY: check emit build run clean\n\n";
    mk += "check:\n\t$(SMELT) check $(SMELT_FLAGS) $(ENTRY)\n\n";
    mk += "emit:\n\t$(SMELT) emit $(SMELT_FLAGS) -o $(BUILD_DIR)/out.c $(ENTRY)\n\n";
    mk += "build:\n\t$(SMELT) build $(SMELT_FLAGS) --cc $(CC) --cflags \"$(CFLAGS)\" -b $(BUILD_DIR) -o $(OUT) $(ENTRY)\n\n";
    mk += "run:\n\t$(SMELT) run $(SMELT_FLAGS) --cc $(CC) --cflags \"$(CFLAGS)\" -b $(BUILD_DIR) -o $(OUT) $(ENTRY)\n\n";
    mk += "clean:\n\t$(SMELT) clean\n";
    if (!write_file(mk_path, mk)) {
        std::cerr << "error: failed to write " << mk_path << "\n";
        return 1;
    }

    return 0;
}

static int cmd_new(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "error: usage: smelt new <name> [--type <app|lib|bare>]\n";
        return 1;
    }

    std::string name;
    std::string type = "app";

    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--type") {
            if (i + 1 >= argc) {
                std::cerr << "error: --type expects a value\n";
                return 1;
            }
            type = argv[++i];
        } else if (arg.size() > 0 && arg[0] == '-') {
            std::cerr << "error: unknown option: " << arg << "\n";
            return 1;
        } else if (name.empty()) {
            name = arg;
        } else {
            std::cerr << "error: unexpected argument: " << arg << "\n";
            return 1;
        }
    }

    return scaffold_project(name, type);
}

static std::string detect_runtime_src_dir(const std::string& argv0) {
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

    g_runtime_src_dir = detect_runtime_src_dir(argv[0]);

    ProjectConfig cfg;
    load_project_config(cfg);

    if (cmd == "new") {
        return cmd_new(argc, argv);
    }
    if (cmd == "check") {
        return cmd_check(argc, argv, cfg);
    }
    if (cmd == "emit") {
        return cmd_emit(argc, argv, cfg);
    }
    if (cmd == "build") {
        return cmd_build_like(argc, argv, cfg, false);
    }
    if (cmd == "run") {
        return cmd_build_like(argc, argv, cfg, true);
    }
    if (cmd == "clean") {
        return cmd_clean(argc, argv, cfg);
    }

    std::cerr << "error: unknown command '" << cmd << "'\n";
    print_help();
    return 1;
}

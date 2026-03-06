#include "cli/commands.hpp"

#include <iostream>
#include <string>
#include <vector>

#include "cli/common.hpp"
#include "cli/pipeline.hpp"

namespace smelt {
namespace cli {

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
        << "  -o, --out <file>       write generated C file\n\n"
        << "new options:\n"
        << "  --type <app|lib|bare>\n"
        << "  --template <default|http-app|cli-tool>\n";
}

static int cmd_emit(int argc, char** argv, const ProjectConfig& cfg) {
    std::string target = cfg.entry;
    std::string out = cfg.build_dir + "/out.c";
    FrontendOptions opts;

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
            opts.use_cache = false;
        } else if (arg == "--verbose") {
            opts.verbose = true;
        } else if (arg.size() > 0 && arg[0] == '-') {
            std::cerr << "error: unknown option for emit: " << arg << "\n";
            return 1;
        } else {
            target = arg;
        }
    }

    opts.cache_salt = cfg.cc + "|" + cfg.cflags;
    return run_frontend_pipeline(target, true, out, opts);
}

static int cmd_check(int argc, char** argv, const ProjectConfig& cfg) {
    std::string target = cfg.entry;
    FrontendOptions opts;
    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-cache") {
            opts.use_cache = false;
        } else if (arg == "--verbose") {
            opts.verbose = true;
        } else if (arg.size() > 0 && arg[0] == '-') {
            std::cerr << "error: unknown option for check: " << arg << "\n";
            return 1;
        } else {
            target = arg;
        }
    }
    opts.cache_salt = cfg.cc + "|" + cfg.cflags;
    return run_frontend_pipeline(target, false, "", opts);
}

static int cmd_build_like(int argc, char** argv, const ProjectConfig& cfg, const std::string& runtime_src_dir,
                          bool run_after_build) {
    std::string entry = cfg.entry;
    std::string build_dir = cfg.build_dir;
    std::string cc = cfg.cc;
    std::string cflags = cfg.cflags;
    std::string out_bin = build_dir + "/" + cfg.name;
    bool emit_c_only = false;
    bool verbose = false;
    FrontendOptions opts;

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
            opts.use_cache = false;
        } else if (arg == "--debug") {
            cflags = "-g -O0 -DDEBUG -Wall -Wextra";
        } else if (arg == "--release") {
            cflags = "-O3 -DNDEBUG -Wall -Wextra";
        } else if (arg == "--verbose") {
            verbose = true;
            opts.verbose = true;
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

    opts.cache_salt = cc + "|" + cflags + "|" + runtime_src_dir;
    if (run_frontend_pipeline(entry, true, c_path, opts) != 0) {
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

    if (compile_c_file(cc, cflags, c_path, out_bin, runtime_src_dir, verbose) != 0) {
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

static int scaffold_project(const std::string& name, const std::string& type,
                            const std::string& template_name) {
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
    if (!(template_name == "default" || template_name == "http-app" || template_name == "cli-tool")) {
        std::cerr << "error: invalid template: " << template_name << "\n";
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
    } else if (template_name == "http-app") {
        main_body += "import http\n\n";
        main_body += "int main() {\n";
        main_body += "    server = http.listen(8080)\n";
        main_body += "    print(\"http server fd={server}\")\n";
        main_body += "    return 0\n";
        main_body += "}\n";
    } else if (template_name == "cli-tool") {
        main_body += "import shell\n\n";
        main_body += "int main() {\n";
        main_body += "    shell.exec(\"echo cli-tool template\")\n";
        main_body += "    return 0\n";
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
    conf += "cache    = true\n";
    conf += "profile  = dev\n";
    conf += "runtime_http = true\n";
    conf += "runtime_thread = true\n";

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

    if (template_name == "cli-tool") {
        std::string wdir = name + "/wrappers";
        std::string edir = name + "/extern";
        ensure_dir(wdir);
        ensure_dir(edir);
        write_file(wdir + "/ncurses.h",
                   "#ifndef PROJECT_NCURSES_H\n#define PROJECT_NCURSES_H\n#include <ncurses.h>\n#endif\n");
        write_file(edir + "/ncurses.smt",
                   "module extern.ncurses\nextern \"ncurses.h\" {\n    int initscr()\n    int endwin()\n}\n");
    }

    return 0;
}

static int cmd_new(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "error: usage: smelt new <name> [--type <app|lib|bare>] [--template <default|http-app|cli-tool>]\n";
        return 1;
    }

    std::string name;
    std::string type = "app";
    std::string template_name = "default";

    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--type") {
            if (i + 1 >= argc) {
                std::cerr << "error: --type expects a value\n";
                return 1;
            }
            type = argv[++i];
        } else if (arg == "--template") {
            if (i + 1 >= argc) {
                std::cerr << "error: --template expects a value\n";
                return 1;
            }
            template_name = argv[++i];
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

    return scaffold_project(name, type, template_name);
}

int run_cli(int argc, char** argv) {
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

    std::string runtime_src_dir = detect_runtime_src_dir(argv[0]);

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
        return cmd_build_like(argc, argv, cfg, runtime_src_dir, false);
    }
    if (cmd == "run") {
        return cmd_build_like(argc, argv, cfg, runtime_src_dir, true);
    }
    if (cmd == "clean") {
        return cmd_clean(argc, argv, cfg);
    }

    std::cerr << "error: unknown command '" << cmd << "'\n";
    print_help();
    return 1;
}

} // namespace cli
} // namespace smelt

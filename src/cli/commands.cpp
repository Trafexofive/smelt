#include "cli/commands.hpp"

#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <sstream>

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
        << "  bind     generate extern stubs from a C header\n"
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
        << "  --template <default|http-app|cli-tool>\n\n"
        << "bind options:\n"
        << "  -o, --out <file>       write generated .smt extern file\n"
        << "  --module <name>        module name (default: extern.<header_stem>)\n";
}

static std::string basename_of(const std::string& path) {
    std::string::size_type slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return path;
    }
    return path.substr(slash + 1);
}

static std::string stem_of(const std::string& file) {
    std::string::size_type dot = file.find_last_of('.');
    if (dot == std::string::npos) {
        return file;
    }
    return file.substr(0, dot);
}

static std::string sanitize_ident(const std::string& in) {
    std::string out;
    std::string::size_type i;
    for (i = 0; i < in.size(); ++i) {
        char c = in[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') {
            out.push_back(c);
        } else {
            out.push_back('_');
        }
    }
    if (out.empty()) {
        out = "bind";
    }
    return out;
}

static std::string fallback_arg_name(int idx) {
    std::ostringstream oss;
    oss << "arg" << idx;
    return oss.str();
}

static std::string map_c_type(const std::string& ctype, bool pointer) {
    std::string t = trim(ctype);

    // Handle pointer types
    if (pointer) {
        if (t.find("char") != std::string::npos) {
            return "str";
        }
        return "any";
    }

    // Handle void
    if (t == "void") {
        return "void";
    }

    // Handle bool types
    if (t == "bool" || t == "_Bool") {
        return "bool";
    }

    // Handle integer types
    if (t == "int" || t == "signed int") {
        return "int";
    }
    if (t == "unsigned int" || t == "uint") {
        return "uint";
    }
    if (t == "short" || t == "signed short") {
        return "i16";
    }
    if (t == "unsigned short") {
        return "u16";
    }
    if (t == "long" || t == "signed long") {
        return "i64";
    }
    if (t == "unsigned long") {
        return "u64";
    }
    if (t == "long long" || t == "signed long long") {
        return "i64";
    }
    if (t == "unsigned long long") {
        return "u64";
    }
    if (t == "char") {
        return "byte";
    }
    if (t == "signed char") {
        return "i8";
    }
    if (t == "unsigned char") {
        return "u8";
    }
    if (t == "size_t") {
        return "uint";
    }
    if (t == "ptrdiff_t") {
        return "int";
    }

    // Handle float types
    if (t == "float") {
        return "f32";
    }
    if (t == "double") {
        return "f64";
    }
    if (t == "long double") {
        return "f64";
    }

    // Handle raylib and common struct types - keep as-is for instance reference
    // These will be defined as instances in the generated file
    static const char* known_types[] = {
        "Vector2", "Vector3", "Vector4",
        "Matrix",
        "Color",
        "Rectangle",
        "Image",
        "Texture", "Texture2D", "TextureCubemap",
        "RenderTexture", "RenderTexture2D",
        "NPatchInfo",
        "GlyphInfo",
        "Font",
        "Camera3D", "Camera2D", "Camera",
        "Mesh",
        "Shader",
        "MaterialMap",
        "Material",
        "Transform",
        "BoneInfo", "Bone",
        "Model",
        "ModelAnimation",
        "Ray",
        "RayCollision",
        "BoundingBox",
        "Wave",
        "Sound",
        "Music",
        "AudioStream",
        "VRDeviceDescriptor",
        "VrStereoConfig",
        "FilePathList",
        "AutomationEvent",
        "AutomationEventList",
        NULL
    };

    for (int i = 0; known_types[i] != NULL; ++i) {
        if (t == known_types[i]) {
            return t;  // Return as-is, will reference instance type
        }
    }

    // Default: treat unknown struct types as instance types
    // This allows raylib structs to pass through
    if (t[0] >= 'A' && t[0] <= 'Z') {
        return t;
    }

    return "int";
}

static bool parse_param(const std::string& raw, int idx, std::string& out) {
    std::string p = trim(raw);
    std::string::size_type sp;
    std::string name;
    std::string ctype;
    bool pointer = false;

    if (p.empty() || p == "void" || p == "...") {
        out.clear();
        return false;
    }

    while (p.find("const ") != std::string::npos) {
        p = trim(p.substr(0, p.find("const ")) + p.substr(p.find("const ") + 6));
    }

    sp = p.find_last_of(" \t");
    if (sp == std::string::npos) {
        ctype = p;
        name = fallback_arg_name(idx);
    } else {
        ctype = trim(p.substr(0, sp));
        name = trim(p.substr(sp + 1));
    }

    if (!name.empty() && name[0] == '*') {
        pointer = true;
        name = trim(name.substr(1));
    }
    if (ctype.find('*') != std::string::npos) {
        pointer = true;
        while (ctype.find('*') != std::string::npos) {
            ctype.erase(ctype.find('*'), 1);
        }
        ctype = trim(ctype);
    }
    if (name.empty()) {
        name = fallback_arg_name(idx);
    }
    name = sanitize_ident(name);

    out = map_c_type(ctype, pointer) + " " + name;
    return true;
}

static bool parse_c_decl(const std::string& line, std::string& sig_out) {
    std::string decl = trim(line);
    std::string::size_type lp;
    std::string::size_type rp;
    std::string left;
    std::string args;
    std::string::size_type sp;
    std::string name;
    std::string ret;
    bool ret_ptr = false;
    std::vector<std::string> smt_params;
    std::vector<std::string>::size_type i;

    if (decl.empty() || decl[0] == '#' || decl.find("typedef") != std::string::npos) {
        return false;
    }
    if (decl.find(';') == std::string::npos || decl.find('(') == std::string::npos ||
        decl.find(')') == std::string::npos) {
        return false;
    }

    if (decl.find("extern ") == 0) {
        decl = trim(decl.substr(7));
    }

    lp = decl.find('(');
    rp = decl.find(')', lp);
    if (lp == std::string::npos || rp == std::string::npos) {
        return false;
    }

    left = trim(decl.substr(0, lp));
    args = trim(decl.substr(lp + 1, rp - lp - 1));
    if (left.find("static") == 0 || left.find("inline") != std::string::npos) {
        return false;
    }

    // Strip common macros (RLAPI, RLAPIV, etc.)
    while (left.find("RLAPI") == 0 || left.find("API") == 0 ||
           left.find("EXTERN") == 0 || left.find("EXPORT") == 0) {
        std::string::size_type space = left.find_first_of(" \t");
        if (space == std::string::npos) break;
        left = trim(left.substr(space));
    }

    sp = left.find_last_of(" \t");
    if (sp == std::string::npos) {
        return false;
    }

    name = trim(left.substr(sp + 1));
    ret = trim(left.substr(0, sp));
    if (!name.empty() && name[0] == '*') {
        ret_ptr = true;
        name = trim(name.substr(1));
    }
    if (ret.find('*') != std::string::npos) {
        ret_ptr = true;
        while (ret.find('*') != std::string::npos) {
            ret.erase(ret.find('*'), 1);
        }
        ret = trim(ret);
    }
    name = sanitize_ident(name);

    if (!args.empty()) {
        std::string cur;
        int param_idx = 0;
        std::string::size_type k;
        for (k = 0; k <= args.size(); ++k) {
            char ch = (k < args.size()) ? args[k] : ',';
            if (ch == ',') {
                std::string smt_p;
                if (parse_param(cur, param_idx++, smt_p)) {
                    smt_params.push_back(smt_p);
                }
                cur.clear();
            } else {
                cur.push_back(ch);
            }
        }
    }

    sig_out = "    " + map_c_type(ret, ret_ptr) + " " + name + "(";
    for (i = 0; i < smt_params.size(); ++i) {
        if (i > 0) {
            sig_out += ", ";
        }
        sig_out += smt_params[i];
    }
    sig_out += ")";
    return true;
}

static int cmd_bind(int argc, char** argv) {
    std::string header_path;
    std::string out_path;
    std::string module_name;
    std::string src;
    std::string header_base;
    std::string header_stem;
    std::string out;
    bool in_block_comment = false;

    int i;
    for (i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-o" || arg == "--out") {
            if (i + 1 >= argc) {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            out_path = argv[++i];
        } else if (arg == "--module") {
            if (i + 1 >= argc) {
                std::cerr << "error: --module expects a value\n";
                return 1;
            }
            module_name = argv[++i];
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "error: unknown option for bind: " << arg << "\n";
            return 1;
        } else if (header_path.empty()) {
            header_path = arg;
        } else {
            std::cerr << "error: unexpected argument: " << arg << "\n";
            return 1;
        }
    }

    if (header_path.empty()) {
        std::cerr << "error: usage: smelt bind <header.h> [-o out.smt] [--module <name>]\n";
        return 1;
    }
    if (!read_file(header_path, src)) {
        std::cerr << "error: failed to read header: " << header_path << "\n";
        return 1;
    }

    header_base = basename_of(header_path);
    header_stem = sanitize_ident(stem_of(header_base));
    if (module_name.empty()) {
        module_name = header_stem;
    }
    if (out_path.empty()) {
        out_path = header_stem + ".smt";
    }

    // Generate output
    out += "module ";
    out += module_name;
    out += "\n\n";

    // Note: We don't generate instance declarations for struct types.
    // The C header already defines them, and we just reference them as opaque types.
    // This avoids redefinition conflicts.

    out += "extern \"";
    out += header_base;
    out += "\" {\n";

    // Second pass: parse function declarations
    {
        std::istringstream in(src);
        std::string line;
        std::string stmt;
        in_block_comment = false;

        while (std::getline(in, line)) {
            std::string cleaned;
            std::string::size_type j = 0;

            while (j < line.size()) {
                if (!in_block_comment && j + 1 < line.size() && line[j] == '/' && line[j + 1] == '*') {
                    in_block_comment = true;
                    j += 2;
                    continue;
                }
                if (in_block_comment && j + 1 < line.size() && line[j] == '*' && line[j + 1] == '/') {
                    in_block_comment = false;
                    j += 2;
                    continue;
                }
                if (!in_block_comment && j + 1 < line.size() && line[j] == '/' && line[j + 1] == '/') {
                    break;
                }
                if (!in_block_comment) {
                    cleaned.push_back(line[j]);
                }
                ++j;
            }

            std::string tline = trim(cleaned);
            if (!tline.empty() && tline[0] == '#') {
                continue;
            }

            // Track extern "C" blocks - skip the block markers but parse content
            if (tline.find("extern \"C\"") != std::string::npos) {
                // Remove extern "C" { from the line
                size_t brace = tline.find('{');
                if (brace != std::string::npos) {
                    tline = trim(tline.substr(brace + 1));
                }
            }
            if (tline == "}") {
                continue;  // Skip closing brace
            }
            // Remove standalone closing braces
            if (!tline.empty() && tline[0] == '}' && tline.find_first_not_of("} \t") == std::string::npos) {
                continue;
            }

            if (!tline.empty()) {
                if (!stmt.empty()) {
                    stmt += " ";
                }
                stmt += tline;
            }

            while (stmt.find(';') != std::string::npos) {
                std::string::size_type semi = stmt.find(';');
                std::string decl = trim(stmt.substr(0, semi + 1));
                std::string sig;
                if (parse_c_decl(decl, sig)) {
                    out += sig;
                    out += "\n";
                }
                if (semi + 1 >= stmt.size()) {
                    stmt.clear();
                } else {
                    stmt = trim(stmt.substr(semi + 1));
                }
            }
        }
    }

    out += "}\n";

    if (!write_file(out_path, out)) {
        std::cerr << "error: failed to write output: " << out_path << "\n";
        return 1;
    }
    std::cout << "generated " << out_path << "\n";
    return 0;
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

    opts.cache_salt = cfg.cc + "|" + cfg.cflags + "|emitter-v6";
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
    opts.cache_salt = cfg.cc + "|" + cfg.cflags + "|emitter-v6";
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

    opts.cache_salt = cc + "|" + cflags + "|" + runtime_src_dir + "|emitter-v6";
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

    std::string conf_path = name + "/.smelt.yml";
    std::string conf;
    conf += "name: ";
    conf += name;
    conf += "\nversion: 0.1.0\nentry: ";
    conf += entry;
    conf += "\nbuild: build/\ncc: gcc\ncflags: -O2 -Wall -Wextra\nthreads: true\n";
    conf += "gc: boehm\nstd: true\n";
    conf += "cache: true\n";
    conf += "profile: dev\n";
    conf += "runtime_http: true\n";
    conf += "runtime_thread: true\n";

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
                   "#ifndef PROJECT_NCURSES_H\n#define PROJECT_NCURSES_H\n#include <curses.h>\n#endif\n");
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
    if (cmd == "bind") {
        return cmd_bind(argc, argv);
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

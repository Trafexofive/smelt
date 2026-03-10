#include "backend/emitter.hpp"
#include <iostream>
#include <typeinfo>
#include <cctype>

namespace smelt {

Emitter::Emitter(ErrorReporter &errors)
    : errors_(errors), indent_level_(0), in_main_(false), has_args_(false),
      current_return_type_(""), returns_instance_(false) {
}

bool Emitter::emit_c(ProgramNode *program, const std::string &out_path,
                     const std::string & /*entry_source*/,
                     const smelt::Resolver::Metadata & /*metadata*/) {
    if (!program)
        return false;

    out_.open(out_path.c_str());
    if (!out_) {
        errors_.error(out_path, 0, 0, "Could not open output file.");
        return false;
    }

    program->accept(*this);

    out_.close();
    return true;
}

void Emitter::indent() {
    for (int i = 0; i < indent_level_; ++i) {
        out_ << "    ";
    }
}

std::string Emitter::to_c_type(const std::string &type_name) {
    // Primitives stay on stack
    if (type_name == "int" || type_name == "i32")
        return "int";
    if (type_name == "float" || type_name == "f64")
        return "double";
    if (type_name == "f32")
        return "float";
    if (type_name == "bool")
        return "int";
    if (type_name == "void")
        return "void";
    if (type_name == "byte" || type_name == "u8")
        return "unsigned char";
    if (type_name == "i8")
        return "signed char";
    if (type_name.empty())
        return "int";

    // Strings are already pointers (GC-managed)
    if (type_name == "str")
        return "const char*";

    // Handle pointer types: *T (prefix) or T* (suffix)
    if (type_name.size() > 0 && type_name[0] == '*') {
        std::string base = type_name.substr(1);
        return to_c_type(base) + "*";
    }
    if (type_name.size() > 0 && type_name[type_name.size()-1] == '*') {
        // Already a pointer type, return as-is
        return type_name;
    }

    // Handle nullable types: T? -> use pointer for MVP
    if (type_name.size() > 0 && type_name[type_name.size()-1] == '?') {
        std::string base = type_name.substr(0, type_name.size() - 1);
        return to_c_type(base) + "*";
    }

    // Handle dynamic arrays: T[] - GC-managed pointer
    if (type_name.size() >= 2 && type_name.substr(type_name.size()-2) == "[]") {
        std::string base = type_name.substr(0, type_name.size() - 2);
        return to_c_type(base) + "*"; // GC-managed array pointer
    }

    // Handle fixed arrays: T[N]
    if (type_name.find('[') != std::string::npos && type_name.find(']') != std::string::npos) {
        size_t bracket = type_name.find('[');
        std::string base = type_name.substr(0, bracket);
        std::string suffix = type_name.substr(bracket);
        return to_c_type(base) + suffix;
    }

    // Handle map types: map_K_V
    if (type_name.size() > 4 && type_name.substr(0, 4) == "map_") {
        return "void*"; // MVP: use void pointer, runtime handles it
    }

    // Instance types are GC-managed pointers
    if (instance_types_.count(type_name)) {
        return type_name + "*";
    }

    // Heuristic: if type name starts with capital letter, it's likely an instance type
    if (type_name.size() > 0 && type_name[0] >= 'A' && type_name[0] <= 'Z') {
        return type_name + "*";
    }

    // Fallback: return as-is (might be a custom type)
    return type_name;
}

std::string Emitter::get_expr_type(Expr *expr) {
    if (LiteralExpr *lit = dynamic_cast<LiteralExpr *>(expr)) {
        if (lit->value.type == TOK_STRING)
            return "str";
        if (lit->value.type == TOK_INT)
            return "int";
        if (lit->value.type == TOK_FLOAT)
            return "float";
        if (lit->value.type == TOK_KW_TRUE || lit->value.type == TOK_KW_FALSE)
            return "bool";
    }
    if (VariableExpr *var = dynamic_cast<VariableExpr *>(expr)) {
        if (var_types_.count(var->name.lexeme)) {
            std::string t = var_types_[var->name.lexeme];
            // var_types_ now stores C types directly
            // Normalize type names for proper format specifier detection
            if (t == "f32") return "float";
            if (t == "f64") return "double";
            return t;  // Already C type
        }
        // Check if it's an args field
        if (has_args_ && args_field_types_.count(var->name.lexeme)) {
            std::string t = args_field_types_[var->name.lexeme];
            // Normalize type names for proper format specifier detection
            if (t == "f32") return "float";
            if (t == "f64") return "double";
            return t;
        }
        // Check if it's an instance type name
        if (instance_types_.count(var->name.lexeme)) {
            return to_c_type(var->name.lexeme);  // Return C type (Person*)
        }
        // Fallback: check if variable name starts with lowercase (likely an instance variable)
        // This is a heuristic to handle cases where var_types_ isn't populated
        if (var->name.lexeme.size() > 0 &&
            var->name.lexeme[0] >= 'a' && var->name.lexeme[0] <= 'z') {
            // Could be an instance variable - return a placeholder type
            // This will be fixed when var_types_ is properly populated
            return "void*";
        }
        return "int"; // fallback
    }
    if (CallExpr *call = dynamic_cast<CallExpr *>(expr)) {
        if (VariableExpr *v = dynamic_cast<VariableExpr *>(call->callee)) {
            // Check if this is a direct constructor call: Person(...)
            if (instance_types_.count(v->name.lexeme)) {
                return to_c_type(v->name.lexeme);  // Return C type (Person*)
            }
            if (func_types_.count(v->name.lexeme)) {
                std::string t = func_types_[v->name.lexeme];
                // Normalize type names for proper format specifier detection
                if (t == "f32") return "float";
                if (t == "f64") return "double";
                return t;
            }
            // Known runtime string functions return str
            if (v->name.lexeme == "smelt_str_concat_raw" || v->name.lexeme == "smelt_str_eq_raw" ||
                v->name.lexeme == "smelt_str_format_int" || v->name.lexeme == "smelt_str_format_float" ||
                v->name.lexeme == "smelt_str_repeat" || v->name.lexeme == "smelt_str_pad_left" ||
                v->name.lexeme == "smelt_str_pad_right" || v->name.lexeme == "smelt_str_substr") {
                return "str";
            }
            // Known wrapper string functions return str
            if (v->name.lexeme == "format_int" || v->name.lexeme == "format_float" ||
                v->name.lexeme == "repeat" || v->name.lexeme == "pad_left" ||
                v->name.lexeme == "pad_right" || v->name.lexeme == "substr" ||
                v->name.lexeme == "left" || v->name.lexeme == "right" ||
                v->name.lexeme == "center" || v->name.lexeme == "trim") {
                return "str";
            }
        }
        if (MemberExpr* m = dynamic_cast<MemberExpr*>(call->callee)) {
            std::string full_name = get_expr_type(m->object) + "_" + m->property.lexeme;
            if (func_types_.count(full_name)) {
                std::string t = func_types_[full_name];
                // Normalize type names for proper format specifier detection
                if (t == "f32") return "float";
                if (t == "f64") return "double";
                return t;
            }
            // Check for module.function string functions
            if (m->property.lexeme == "format_int" || m->property.lexeme == "format_float" ||
                m->property.lexeme == "repeat" || m->property.lexeme == "pad_left" ||
                m->property.lexeme == "pad_right" || m->property.lexeme == "substr" ||
                m->property.lexeme == "left" || m->property.lexeme == "right" ||
                m->property.lexeme == "center" || m->property.lexeme == "trim") {
                return "str";
            }
        }
    }
    // Handle array access: arr[index]
    if (BinaryExpr *bin = dynamic_cast<BinaryExpr *>(expr)) {
        if (bin->op.type == TOK_LBRACKET) {
            // Array access - get element type from array type
            std::string arr_type = get_expr_type(bin->left);
            // Remove * to get element type
            if (arr_type.size() > 0 && arr_type[arr_type.size()-1] == '*') {
                return arr_type.substr(0, arr_type.size() - 1);
            }
        }
    }
    // Handle array literals: [1, 2, 3] or [[1,2],[3,4]]
    if (ArrayLiteralExpr *arr = dynamic_cast<ArrayLiteralExpr *>(expr)) {
        if (!arr->elements.empty() && arr->elements[0]) {
            std::string elem_type = get_expr_type(arr->elements[0]);
            // Return pointer type for array
            return elem_type + "*";
        }
        return "int*";
    }
    // Handle map literals: {"key": value, ...}
    if (MapLiteralExpr *map = dynamic_cast<MapLiteralExpr *>(expr)) {
        return "smelt_map_t*";
    }
    // Handle member access: obj.field
    if (MemberExpr *m = dynamic_cast<MemberExpr *>(expr)) {
        // Get object type
        std::string obj_type = get_expr_type(m->object);
        // Check if object is an instance pointer
        if (obj_type.size() > 0 && obj_type[obj_type.size()-1] == '*') {
            std::string base_type = obj_type.substr(0, obj_type.size() - 1);
            // Look up field type
            std::string field_key = base_type + "." + m->property.lexeme;
            if (var_types_.count(field_key)) {
                std::string field_type = var_types_[field_key];
                // Convert to C type
                return to_c_type(field_type);
            }
        }
    }
    // String concatenation returns str
    if (BinaryExpr *bin = dynamic_cast<BinaryExpr *>(expr)) {
        if (bin->op.type == TOK_PLUS) {
            std::string lhs = get_expr_type(bin->left);
            std::string rhs = get_expr_type(bin->right);
            if ((lhs == "str" || lhs == "const char*") && (rhs == "str" || rhs == "const char*")) {
                return "str";
            }
        }
    }
    // smelt_str_concat_raw returns str
    if (CallExpr *call = dynamic_cast<CallExpr *>(expr)) {
        if (VariableExpr *v = dynamic_cast<VariableExpr *>(call->callee)) {
            if (v->name.lexeme == "smelt_str_concat_raw") {
                return "str";
            }
        }
    }
    if (MemberExpr* m = dynamic_cast<MemberExpr*>(expr)) {
        // Check if it's args.field access
        if (has_args_ && m->object && dynamic_cast<VariableExpr*>(m->object)) {
            VariableExpr* v = dynamic_cast<VariableExpr*>(m->object);
            if (v->name.lexeme == "args" && args_field_types_.count(m->property.lexeme)) {
                return args_field_types_[m->property.lexeme];
            }
        }
        // Field access - check var_types_ for "Instance.field" pattern
        std::string obj_type = get_expr_type(m->object);
        std::string field_key = obj_type + "." + m->property.lexeme;
        if (var_types_.count(field_key)) {
            return var_types_[field_key];
        }
        return "int";
    }
    return "int";
}

// Visitor implementation

void Emitter::visit_program(ProgramNode &node) {
    out_ << "/* Generated by Smelt */\n";
    out_ << "#include <stdio.h>\n";
    out_ << "#include <stdlib.h>\n";
    out_ << "#include <string.h>\n";
    out_ << "#include \"smelt_str.h\"\n";
    out_ << "#include \"smelt_gc.h\"\n";
    out_ << "#include \"smelt_map.h\"\n";

    // First pass: emit extern blocks (they contain #include directives)
    for (size_t i = 0; i < node.statements.size(); ++i) {
        StatementNode *stmt = node.statements[i];
        if (ExternBlock *ext = dynamic_cast<ExternBlock *>(stmt)) {
            ext->accept(*this);
        }
    }

    out_ << "\n";

    std::vector<StatementNode *> globals;
    std::vector<StatementNode *> main_stmts;
    ArgsDecl* args_decl = NULL;
    FuncDecl* main_func = NULL;

    // Collect info
    for (size_t i = 0; i < node.statements.size(); ++i) {
        StatementNode *stmt = node.statements[i];
        if (ImportDecl *imp = dynamic_cast<ImportDecl *>(stmt)) {
            imported_modules_.insert(imp->path);
        } else if (stmt && dynamic_cast<ExternBlock *>(stmt)) {
            // Already emitted above, skip
        } else if (ConstDecl *cd = dynamic_cast<ConstDecl *>(stmt)) {
            globals.push_back(cd);
        } else if (FuncDecl *fd = dynamic_cast<FuncDecl *>(stmt)) {
            func_types_[fd->name.lexeme] = fd->return_type;
            if (fd->name.lexeme == "main") {
                main_func = fd;
            } else {
                globals.push_back(fd);
            }
        } else if (InstanceDecl *id = dynamic_cast<InstanceDecl *>(stmt)) {
            globals.push_back(id);
            // Register instance type early for type inference
            instance_types_.insert(id->name.lexeme);
        } else if (ArgsDecl *ad = dynamic_cast<ArgsDecl *>(stmt)) {
            args_decl = ad;
        } else {
            main_stmts.push_back(stmt);
        }
    }

    // Emit args struct and parsing function first if present
    if (args_decl) {
        args_decl->accept(*this);
    }

    // Emit extern_func_list and instances (excluding main)
    for (size_t i = 0; i < globals.size(); ++i) {
        globals[i]->accept(*this);
        out_ << "\n";
    }

    // Emit main function
    if (main_func || !main_stmts.empty()) {
        if (has_args_) {
            // Emit main with argc/argv and args parsing
            out_ << "int main(int argc, char** argv) {\n";
            indent_level_++;
            indent();
            out_ << "smelt_gc_init();\n";
            indent();
            out_ << "smelt_gc_scope_enter();\n";
            indent();
            out_ << "Args args = parse_args(argc, argv);\n";

            in_main_ = true;

            // Emit main function body statements if it exists
            if (main_func && main_func->body) {
                for (size_t i = 0; i < main_func->body->statements.size(); ++i) {
                    main_func->body->statements[i]->accept(*this);
                }
            }
            // Emit top-level statements
            for (size_t i = 0; i < main_stmts.size(); ++i) {
                main_stmts[i]->accept(*this);
            }
            in_main_ = false;

            // Only emit return 0; if the last statement wasn't a return
            bool has_return = false;
            if (main_func && main_func->body && !main_func->body->statements.empty()) {
                has_return = dynamic_cast<ReturnStmt*>(main_func->body->statements.back()) != NULL;
            }
            if (!has_return && !main_stmts.empty()) {
                has_return = dynamic_cast<ReturnStmt*>(main_stmts.back()) != NULL;
            }
            if (!has_return) {
                indent();
                out_ << "smelt_gc_scope_exit();\n";
                indent();
                out_ << "smelt_gc_free_all();\n";
                indent();
                out_ << "return 0;\n";
            }
            indent_level_--;
            out_ << "}\n";
        } else if (main_func) {
            // main_func exists but no args - emit normally with GC wrapper
            // First emit GC init
            out_ << "int main(int argc, char** argv) {\n";
            indent_level_++;
            indent();
            out_ << "smelt_gc_init();\n";
            indent();
            out_ << "(void)argc; (void)argv;\n";

            // Emit main function body directly (not the signature)
            in_main_ = true;
            if (main_func->body) {
                for (size_t i = 0; i < main_func->body->statements.size(); ++i) {
                    main_func->body->statements[i]->accept(*this);
                }
            }
            in_main_ = false;

            indent_level_--;
            out_ << "}\n";
        } else {
            // Emit wrapper for top-level statements
            out_ << "int main(int argc, char** argv) {\n";
            indent_level_++;
            indent();
            out_ << "smelt_gc_init();\n";
            indent();
            out_ << "(void)argc; (void)argv;\n";

            in_main_ = true;
            for (size_t i = 0; i < main_stmts.size(); ++i) {
                main_stmts[i]->accept(*this);
            }
            in_main_ = false;

            // Only emit cleanup and return if last statement wasn't a return
            bool has_return = !main_stmts.empty() &&
                dynamic_cast<ReturnStmt*>(main_stmts.back()) != NULL;
            if (!has_return) {
                indent();
                out_ << "smelt_gc_free_all();\n";
                indent();
                out_ << "return 0;\n";
            }
            indent_level_--;
            out_ << "}\n";
        }
    }
}

// Escape string for C output
static std::string escape_for_c(const std::string& s) {
    std::string result;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        switch (c) {
            case '\n': result += "\\n"; break;
            case '\t': result += "\\t"; break;
            case '\r': result += "\\r"; break;
            case '\b': result += "\\b"; break;
            case '\0': result += "\\0"; break;
            case '\\': result += "\\\\"; break;
            case '"': result += "\\\""; break;
            default:
                if (c >= 32 && c < 127) {
                    result += c;
                } else {
                    // Hex escape for non-printable characters
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\x%02X", (unsigned char)c);
                    result += buf;
                }
        }
    }
    return result;
}

void Emitter::visit_literal_expr(LiteralExpr &node) {
    if (node.value.type == TOK_STRING) {
        out_ << "\"" << escape_for_c(node.value.lexeme) << "\"";
    } else if (node.value.type == TOK_KW_TRUE) {
        out_ << "1";
    } else if (node.value.type == TOK_KW_FALSE) {
        out_ << "0";
    } else if (node.value.type == TOK_KW_NULL) {
        out_ << "NULL";
    } else {
        out_ << node.value.lexeme;
    }
}

void Emitter::visit_variable_expr(VariableExpr &node) {
    // Only use args.X form when we're inside the main function
    if (has_args_ && in_main_ && args_field_names_.count(node.name.lexeme)) {
        out_ << "args." << node.name.lexeme;
    } else {
        out_ << node.name.lexeme;
    }
}

void Emitter::visit_binary_expr(BinaryExpr &node) {
    std::string lhs_type = get_expr_type(node.left);
    std::string rhs_type = get_expr_type(node.right);

    // Check for operator overloading: if LHS is an instance, look for overloaded operator
    if (instance_types_.count(lhs_type)) {
        std::string op_name = node.op.lexeme;
        std::string safe_op = op_name;
        // Convert operator symbol to safe function name
        if (op_name == "+") safe_op = "add";
        else if (op_name == "-") safe_op = "sub";
        else if (op_name == "*") safe_op = "mul";
        else if (op_name == "/") safe_op = "div";
        else if (op_name == "==") safe_op = "eq";
        else if (op_name == "!=") safe_op = "neq";
        else if (op_name == "<") safe_op = "lt";
        else if (op_name == ">") safe_op = "gt";
        else if (op_name == "<=") safe_op = "le";
        else if (op_name == ">=") safe_op = "ge";

        std::string method_key = lhs_type + "_" + safe_op;
        if (func_types_.count(method_key)) {
            // Check if operator returns an instance
            std::string ret_type = func_types_[method_key];
            bool returns_instance = instance_types_.count(ret_type) > 0;

            if (returns_instance) {
                // Use GCC statement expression: ({ Type __tmp; fn(&__tmp, &lhs, &rhs); __tmp; })
                out_ << "({ " << ret_type << " __tmp; ";
                out_ << lhs_type << "_" << safe_op << "(&__tmp, &";
                node.left->accept(*this);
                out_ << ", ";
                if (instance_types_.count(rhs_type)) {
                    out_ << "&";
                }
                node.right->accept(*this);
                out_ << "); __tmp; })";
            } else {
                // Regular operator call
                out_ << lhs_type << "_" << safe_op << "(&";
                node.left->accept(*this);
                out_ << ", ";
                if (instance_types_.count(rhs_type)) {
                    out_ << "&";
                }
                node.right->accept(*this);
                out_ << ")";
            }
            return;
        }
    }

    if (node.op.type == TOK_PLUS &&
        (lhs_type == "str" || lhs_type == "const char*") &&
        (rhs_type == "str" || rhs_type == "const char*")) {
        out_ << "smelt_str_concat_raw(";
        node.left->accept(*this);
        out_ << ", ";
        node.right->accept(*this);
        out_ << ")";
        return;
    }

    if (node.op.type == TOK_EQEQ &&
        (lhs_type == "str" || lhs_type == "const char*") &&
        (rhs_type == "str" || rhs_type == "const char*")) {
        out_ << "smelt_str_eq_raw(";
        node.left->accept(*this);
        out_ << ", ";
        node.right->accept(*this);
        out_ << ")";
        return;
    }

    if (node.op.type == TOK_NEQ &&
        (lhs_type == "str" || lhs_type == "const char*") &&
        (rhs_type == "str" || rhs_type == "const char*")) {
        out_ << "!smelt_str_eq_raw(";
        node.left->accept(*this);
        out_ << ", ";
        node.right->accept(*this);
        out_ << ")";
        return;
    }

    // Handle postfix increment/decrement: expr++ => expr++, expr-- => expr--
    if (node.op.type == TOK_PLUS_PLUS) {
        out_ << "(";
        node.left->accept(*this);
        out_ << "++)";
        return;
    }
    if (node.op.type == TOK_MINUS_MINUS) {
        out_ << "(";
        node.left->accept(*this);
        out_ << "--)";
        return;
    }

    // Handle array indexing: arr[index] or map["key"]
    if (node.op.type == TOK_LBRACKET) {
        // Check if index is an identifier (map key) or expression (array index)
        bool is_map_key = dynamic_cast<VariableExpr*>(node.right) != NULL;

        if (is_map_key) {
            // Map access: m[key] → smelt_map_get_int(m, "key")
            VariableExpr* key_expr = dynamic_cast<VariableExpr*>(node.right);
            out_ << "smelt_map_get_int(";
            node.left->accept(*this);
            out_ << ", \"" << key_expr->name.lexeme << "\")";
        } else {
            // Array access: arr[index] → arr[index]
            node.left->accept(*this);
            out_ << "[";
            node.right->accept(*this);
            out_ << "]";
        }
        return;
    }

    // Handle assignment with implicit type declaration
    if (node.op.type == TOK_EQUAL) {
        // Check for map/array element assignment: arr[index] = value or map["key"] = value
        if (BinaryExpr* index_expr = dynamic_cast<BinaryExpr*>(node.left)) {
            if (index_expr->op.type == TOK_LBRACKET) {
                // Check if index is an identifier (map key) or expression (array index)
                bool is_map_key = dynamic_cast<VariableExpr*>(index_expr->right) != NULL;

                if (is_map_key) {
                    // Map assignment: map[key] = value → smelt_map_set_int(map, "key", value)
                    VariableExpr* key_expr = dynamic_cast<VariableExpr*>(index_expr->right);
                    out_ << "smelt_map_set_int(";
                    index_expr->left->accept(*this);
                    out_ << ", \"" << key_expr->name.lexeme << "\", ";
                    node.right->accept(*this);
                    out_ << ");";
                    return;
                } else {
                    // Array assignment: arr[index] = value
                    index_expr->left->accept(*this);
                    out_ << "[";
                    index_expr->right->accept(*this);
                    out_ << "] = ";
                    node.right->accept(*this);
                    out_ << ";";
                    return;
                }
            }
        }

        if (VariableExpr* var = dynamic_cast<VariableExpr*>(node.left)) {
            // Check if variable is already declared
            if (!var_types_.count(var->name.lexeme) && !args_field_types_.count(var->name.lexeme)) {
                // Infer type from RHS and emit declaration
                std::string c_type = "int";  // Default

                // Check for constructor call: Person(...)
                if (CallExpr* call = dynamic_cast<CallExpr*>(node.right)) {
                    if (VariableExpr* callee = dynamic_cast<VariableExpr*>(call->callee)) {
                        std::string name = callee->name.lexeme;
                        // Check if callee name starts with capital letter (convention for types)
                        if (name.size() > 0 && name[0] >= 'A' && name[0] <= 'Z') {
                            c_type = name + "*";
                        }
                    }
                    // Check for method call: obj.method(...)
                    else if (MemberExpr* member = dynamic_cast<MemberExpr*>(call->callee)) {
                        // Get object type, checking var_types_ first
                        std::string obj_type = "";
                        if (VariableExpr* obj_var = dynamic_cast<VariableExpr*>(member->object)) {
                            if (var_types_.count(obj_var->name.lexeme)) {
                                obj_type = var_types_[obj_var->name.lexeme];
                            }
                        }
                        if (obj_type.empty()) {
                            obj_type = get_expr_type(member->object);
                        }
                        // Strip * suffix for pointer types
                        std::string base_type = obj_type;
                        if (base_type.size() > 0 && base_type[base_type.size()-1] == '*') {
                            base_type = base_type.substr(0, base_type.size() - 1);
                        }
                        // Look up method return type
                        std::string method_key = base_type + "_" + member->property.lexeme;
                        if (func_types_.count(method_key)) {
                            c_type = func_types_[method_key];
                            // Convert to C type
                            c_type = to_c_type(c_type);
                        } else {
                            // Try alternative: maybe base_type needs to be looked up differently
                            // Check if base_type is in instance_types_
                            if (instance_types_.count(base_type)) {
                                // Try again with confirmed instance type
                                std::string retry_key = base_type + "_" + member->property.lexeme;
                                if (func_types_.count(retry_key)) {
                                    c_type = func_types_[retry_key];
                                    c_type = to_c_type(c_type);
                                }
                            }
                            // If still not found, check if it returns an instance by convention
                            // Methods returning instances typically have capital letter return types
                            std::string ret_type = func_types_[method_key];  // May be empty
                            if (!ret_type.empty() && ret_type.size() > 0 &&
                                ret_type[0] >= 'A' && ret_type[0] <= 'Z') {
                                c_type = to_c_type(ret_type);
                            }
                        }
                    }
                }

                // Fallback to get_expr_type if not a constructor
                if (c_type == "int") {
                    c_type = get_expr_type(node.right);
                }

                out_ << c_type << " " << var->name.lexeme << " = ";
                var_types_[var->name.lexeme] = c_type;
                node.right->accept(*this);
                out_ << ";";
                return;
            }
        }
    }

    out_ << "(";
    node.left->accept(*this);

    std::string op = node.op.lexeme;
    if (node.op.type == TOK_IDENT) {
        if (op == "and")
            op = "&&";
        else if (op == "or")
            op = "||";
    }

    out_ << " " << op << " ";
    node.right->accept(*this);
    out_ << ")";
}

void Emitter::visit_unary_expr(UnaryExpr &node) {
    out_ << "(" << node.op.lexeme;
    node.right->accept(*this);
    out_ << ")";
}

void Emitter::visit_call_expr(CallExpr &node) {
    if (MemberExpr* m = dynamic_cast<MemberExpr*>(node.callee)) {
        // Check if this is module.function() call (e.g., term.term_fg())
        if (VariableExpr* var = dynamic_cast<VariableExpr*>(m->object)) {
            if (imported_modules_.count(var->name.lexeme)) {
                // This is a module function call - emit as C function
                out_ << m->property.lexeme << "(";
                for (size_t i = 0; i < node.args.size(); ++i) {
                    if (i > 0) out_ << ", ";
                    node.args[i]->accept(*this);
                }
                out_ << ")";
                return;
            }
        }

        std::string obj_type = "";

        // Check if object is a variable - get its type from var_types_ first
        if (VariableExpr* var = dynamic_cast<VariableExpr*>(m->object)) {
            if (var_types_.count(var->name.lexeme)) {
                obj_type = var_types_[var->name.lexeme];
            }
        }

        // Fallback to get_expr_type if var_types_ didn't have it
        if (obj_type.empty()) {
            obj_type = get_expr_type(m->object);
        }

        // Handle string method calls (e.g., line.contains("/nick"))
        if (obj_type == "str" || obj_type == "const char*") {
            if (m->property.lexeme == "contains") {
                out_ << "(strstr(";
                m->object->accept(*this);
                out_ << ", ";
                node.args[0]->accept(*this);
                out_ << ") != NULL)";
                return;
            }
        }

        // Check if this is static/class member access: TypeName.member
        // e.g., Person.default_name or Math.PI
        // Only treat as static if the object is a type name, not a variable
        if (m->object) {
            // Check if object is a type name (not a variable)
            bool is_type_name = false;
            if (VariableExpr* var = dynamic_cast<VariableExpr*>(m->object)) {
                // Check if this variable is actually a type name (shouldn't happen for normal vars)
                // For now, assume all VariableExpr objects are variables, not type names
                is_type_name = false;
            }

            // Only process static method calls if object is a type name
            if (is_type_name) {
                std::string obj_name = get_expr_type(m->object);
                // Strip * suffix for pointer types
                std::string check_type = obj_type;
                if (check_type.size() > 0 && check_type[check_type.size()-1] == '*') {
                    check_type = check_type.substr(0, check_type.size() - 1);
                }
                if (instance_types_.count(check_type)) {
                    // Static method call: Type_method(arg1, arg2, ...)
                    out_ << check_type << "_" << m->property.lexeme << "(";
                    for (size_t i = 0; i < node.args.size(); ++i) {
                        if (i > 0) out_ << ", ";
                        node.args[i]->accept(*this);
                    }
                    out_ << ")";
                    return;
                }
            }
        }

        // Strip * suffix for pointer types to get base type
        std::string base_type = obj_type;
        if (base_type.size() > 0 && base_type[base_type.size()-1] == '*') {
            base_type = base_type.substr(0, base_type.size() - 1);
        }

        if (base_type != "int" && base_type != "str") { // It's an instance!
            // Check if this is a constructor call: TypeName.new(args)
            if (m->property.lexeme == "new") {
                // Emit constructor function call: TypeName_new(arg1, arg2, ...)
                out_ << base_type << "_new(";
                for (size_t i = 0; i < node.args.size(); ++i) {
                    if (i > 0) out_ << ", ";
                    node.args[i]->accept(*this);
                }
                out_ << ")";
                return;
            }

            // Check if this method returns an instance
            std::string method_key = base_type + "_" + m->property.lexeme;
            std::string ret_type = "";
            bool returns_instance = false;

            // Convert operator symbols to safe names for lookup
            std::string safe_name = m->property.lexeme;
            if (safe_name == "+") safe_name = "add";
            else if (safe_name == "-") safe_name = "sub";
            else if (safe_name == "*") safe_name = "mul";
            else if (safe_name == "/") safe_name = "div";
            else if (safe_name == "==") safe_name = "eq";
            else if (safe_name == "!=") safe_name = "neq";
            else if (safe_name == "<") safe_name = "lt";
            else if (safe_name == ">") safe_name = "gt";
            else if (safe_name == "<=") safe_name = "le";
            else if (safe_name == ">=") safe_name = "ge";

            std::string safe_method_key = base_type + "_" + safe_name;
            if (func_types_.count(safe_method_key)) {
                ret_type = func_types_[safe_method_key];
                returns_instance = instance_types_.count(ret_type) > 0;
            }

            // For instance methods, pass object as first argument (by pointer)
            if (returns_instance) {
                // For instance returns, return pointer directly
                out_ << base_type << "_" << safe_name << "(";
                m->object->accept(*this);
                for (size_t i = 0; i < node.args.size(); ++i) {
                    out_ << ", ";
                    std::string arg_type = get_expr_type(node.args[i]);
                    if (instance_types_.count(arg_type)) {
                        out_ << "&";
                    }
                    node.args[i]->accept(*this);
                }
                out_ << ")";
            } else {
                // Regular instance method: Type_method(obj, args...)
                out_ << base_type << "_" << safe_name << "(";
                m->object->accept(*this);
                for (size_t i = 0; i < node.args.size(); ++i) {
                    out_ << ", ";
                    std::string arg_type = get_expr_type(node.args[i]);
                    if (instance_types_.count(arg_type)) {
                        out_ << "&";
                    }
                    node.args[i]->accept(*this);
                }
                out_ << ")";
            }
            return;
        }
    }

    // Check for direct constructor call: TypeName(args)
    if (VariableExpr *v = dynamic_cast<VariableExpr *>(node.callee)) {
        if (instance_types_.count(v->name.lexeme)) {
            // Direct constructor call: Person("Alice", 30)
            // Emit as GC allocation with member initialization
            std::string type_name = v->name.lexeme;
            out_ << "({ " << type_name << "* __inst = (" << type_name << "*)smelt_gc_alloc(sizeof(" << type_name << ")); ";
            // Initialize members from args using instance_fields_ registry
            if (instance_fields_.count(type_name)) {
                const std::vector<std::string>& fields = instance_fields_[type_name];
                // TODO: Use instance_field_types_ for array field detection
                for (size_t i = 0; i < node.args.size() && i < fields.size(); ++i) {
                    out_ << "__inst->" << fields[i] << " = ";
                    node.args[i]->accept(*this);
                    out_ << "; ";
                }
            }
            out_ << "__inst; })";
            return;
        }

        if (v->name.lexeme == "print") {
            if (node.args.empty()) {
                out_ << "printf(\"\\n\")";
                return;
            }
            Expr *arg = node.args[0];
            std::string type = get_expr_type(arg);

            // Check if it's a string literal with interpolation {expr}
            if (LiteralExpr *lit = dynamic_cast<LiteralExpr *>(arg)) {
                if (lit->value.type == TOK_STRING) {
                    // Parse string for {expr} patterns and build printf format
                    std::string str = lit->value.lexeme;
                    std::string format = "";
                    std::vector<std::string> arg_exprs;
                    std::vector<std::string> arg_types;

                    size_t i = 0;
                    while (i < str.size()) {
                        if (i + 1 < str.size() && str[i] == '{' && str[i+1] != '{') {
                            // Find closing } - handle nested braces
                            size_t end = i + 1;
                            int brace_count = 1;
                            while (end < str.size() && brace_count > 0) {
                                if (str[end] == '{') brace_count++;
                                else if (str[end] == '}') brace_count--;
                                end++;
                            }
                            if (brace_count == 0) {
                                // Extract expression inside braces
                                std::string expr_str = str.substr(i + 1, end - i - 2);
                                arg_exprs.push_back(expr_str);

                                // Determine format specifier using get_expr_type
                                // Create a temporary expression to get the type
                                // For MVP, use heuristics based on expression structure
                                bool is_int = false;
                                bool is_float = false;
                                bool is_string = false;

                                // Check for method call pattern: Type.method(...)
                                size_t dot_pos = expr_str.find('.');
                                size_t paren_pos = expr_str.find('(');
                                size_t bracket_pos = expr_str.find('[');

                                if (dot_pos != std::string::npos && paren_pos != std::string::npos && paren_pos > dot_pos) {
                                    std::string type_name = expr_str.substr(0, dot_pos);
                                    std::string method_name = expr_str.substr(dot_pos + 1, paren_pos - dot_pos - 1);

                                    // Check if type_name is a variable - if so, get its actual type
                                    std::string actual_type = type_name;
                                    if (var_types_.count(type_name)) {
                                        std::string var_type = var_types_[type_name];
                                        // Strip * suffix for pointer types
                                        if (var_type.size() > 0 && var_type[var_type.size()-1] == '*') {
                                            actual_type = var_type.substr(0, var_type.size() - 1);
                                        }
                                    }

                                    std::string method_key = actual_type + "_" + method_name;
                                    if (func_types_.count(method_key)) {
                                        std::string ret_type = func_types_[method_key];
                                        if (ret_type == "int" || ret_type == "i32") is_int = true;
                                        else if (ret_type == "float" || ret_type == "f32") is_float = true;
                                        else if (ret_type == "double" || ret_type == "f64") is_float = true;
                                        else if (ret_type == "str") is_string = true;
                                    }
                                }
                                // Check for array access pattern: arr[index]
                                else if (bracket_pos != std::string::npos) {
                                    // Array access returns element type - assume int for MVP
                                    is_int = true;
                                }
                                // Check for field access pattern: instance.field (no parentheses after dot)
                                else if (dot_pos != std::string::npos && paren_pos == std::string::npos) {
                                    std::string field_name = expr_str.substr(dot_pos + 1);
                                    // Check common float field names
                                    if (field_name == "x" || field_name == "y" || field_name == "z" ||
                                        field_name == "w" || field_name == "r" || field_name == "g" ||
                                        field_name == "b" || field_name == "a") {
                                        is_float = true;
                                    }
                                    // Check common int field names
                                    else if (field_name == "value" || field_name == "age" || field_name == "count" ||
                                        field_name == "id" || field_name == "width" || field_name == "height" ||
                                        field_name == "size" || field_name == "len") {
                                        is_int = true;
                                    }
                                    // Check common string field names
                                    else if (field_name == "name" || field_name == "title" || field_name == "text" ||
                                               field_name == "message") {
                                        is_string = true;
                                    }
                                }
                                // Check for arithmetic operators (independent check for expressions like method() + var)
                                else if (expr_str.find('+') != std::string::npos ||
                                    expr_str.find('-') != std::string::npos ||
                                    expr_str.find('*') != std::string::npos ||
                                    expr_str.find('/') != std::string::npos ||
                                    expr_str.find('%') != std::string::npos) {
                                    is_int = true;
                                }
                                // Check for common variable names
                                else if (expr_str == "i" || expr_str == "j" || expr_str == "k" ||
                                         expr_str == "n" || expr_str == "count" || expr_str == "len" ||
                                         expr_str == "age" || expr_str == "sum" || expr_str == "x" ||
                                         expr_str == "y" || expr_str == "z" || expr_str == "val" ||
                                         expr_str == "num" || expr_str == "id" || expr_str == "port" ||
                                         expr_str == "width" || expr_str == "height" || expr_str == "size" ||
                                         expr_str == "v" || expr_str == "a" || expr_str == "b" ||
                                         expr_str == "c" || expr_str == "d" || expr_str == "e" ||
                                         expr_str == "length" || expr_str == "total" || expr_str == "result") {
                                    is_int = true;
                                }
                                else if (expr_str == "msg" || expr_str == "message" || expr_str == "text" ||
                                         expr_str == "name" || expr_str == "title") {
                                    is_string = true;
                                }
                                else if (expr_str == "f" || expr_str == "ratio" || expr_str == "pi") {
                                    is_float = true;
                                }
                                // Default to %d for unknown expressions (most common case)
                                if (is_float) {
                                    format = format + "%f";
                                    arg_types.push_back("float");
                                } else if (is_string) {
                                    format = format + "%s";
                                    arg_types.push_back("str");
                                } else {
                                    format = format + "%d";  // Default to int
                                    arg_types.push_back("int");
                                }
                                i = end;
                                continue;
                            }
                        }
                        // Escape special chars
                        if (str[i] == '"' || str[i] == '\\') {
                            format = format + "\\";
                        }
                        format = format + str[i];
                        i++;
                    }

                    if (!arg_exprs.empty()) {
                        out_ << "printf(\"" << format << "\\n\"";
                        for (size_t j = 0; j < arg_exprs.size(); j++) {
                            out_ << ", ";
                            // Convert Smelt expressions to C
                            std::string expr = arg_exprs[j];

                            // Handle map access: m[key] → smelt_map_get_int(m, "key")
                            size_t bracket_pos = expr.find('[');
                            if (bracket_pos != std::string::npos) {
                                // Check if this looks like map access (identifier[identifier])
                                size_t close_bracket = expr.find(']', bracket_pos);
                                if (close_bracket != std::string::npos) {
                                    std::string map_name = expr.substr(0, bracket_pos);
                                    std::string key = expr.substr(bracket_pos + 1, close_bracket - bracket_pos - 1);
                                    // Check if key is a simple identifier (not an expression)
                                    bool is_simple_key = true;
                                    for (size_t i = 0; i < key.size(); i++) {
                                        if (!isalnum(key[i]) && key[i] != '_') {
                                            is_simple_key = false;
                                            break;
                                        }
                                    }
                                    if (is_simple_key && !key.empty()) {
                                        out_ << "smelt_map_get_int(" << map_name << ", \"" << key << "\")";
                                        continue;
                                    }
                                }
                            }

                            // Handle method calls with possible operators: Type.method(args) + var -> Type_method(args) + var
                            // Find all method call patterns and convert them
                            std::string result = "";
                            size_t pos = 0;
                            while (pos < expr.size()) {
                                size_t dot_pos = expr.find('.', pos);
                                if (dot_pos == std::string::npos) {
                                    // No more method calls, append rest
                                    result += expr.substr(pos);
                                    break;
                                }
                                // Check if there's a parenthesis after the dot
                                size_t paren_pos = expr.find('(', dot_pos);
                                if (paren_pos == std::string::npos || paren_pos < dot_pos) {
                                    // No parenthesis, this is field access - use -> for pointers
                                    result += expr.substr(pos, dot_pos - pos);
                                    result += "->";
                                    pos = dot_pos + 1;
                                    continue;
                                }
                                // Found Type.method( pattern
                                // Extract type name (everything before the dot that's alphanumeric)
                                std::string type_name = "";
                                int type_end = dot_pos - 1;
                                while (type_end >= 0 && (isalnum(expr[type_end]) || expr[type_end] == '_')) {
                                    type_name = expr[type_end] + type_name;
                                    type_end--;
                                }
                                // Extract method name (between dot and paren)
                                std::string method_name = "";
                                for (size_t i = dot_pos + 1; i < paren_pos && i < expr.size(); i++) {
                                    if (isalnum(expr[i]) || expr[i] == '_') {
                                        method_name += expr[i];
                                    }
                                }
                                // Look up actual type if type_name is a variable
                                std::string actual_type = type_name;
                                if (var_types_.count(type_name)) {
                                    std::string var_type = var_types_[type_name];
                                    if (var_type.size() > 0 && var_type[var_type.size()-1] == '*') {
                                        actual_type = var_type.substr(0, var_type.size() - 1);
                                    }
                                }
                                // Append everything before the type name
                                result += expr.substr(pos, type_end + 1 - pos);
                                // Find closing paren
                                size_t close_paren = expr.find(')', paren_pos);
                                std::string args = "";
                                if (close_paren != std::string::npos) {
                                    args = expr.substr(paren_pos + 1, close_paren - paren_pos - 1);
                                    // Emit as actual_type_method_name(type_name, args)
                                    result += actual_type + "_" + method_name + "(" + type_name;
                                    if (!args.empty()) {
                                        result += ", " + args;
                                    }
                                    result += ")";
                                    pos = close_paren + 1;
                                } else {
                                    // Malformed, just append
                                    result += expr.substr(pos);
                                    break;
                                }
                            }
                            out_ << result;
                        }
                        out_ << ")";
                    } else {
                        out_ << "printf(\"" << format << "\\n\")";
                    }
                    return;
                }
            }

            if (type == "str" || type == "const char*") {
                out_ << "printf(\"%s\\n\", ";
                arg->accept(*this);
            } else if (type == "float" || type == "double") {
                out_ << "printf(\"%f\\n\", ";
                arg->accept(*this);
            } else {
                out_ << "printf(\"%d\\n\", ";
                arg->accept(*this);
            }
            out_ << ")";
            return;
        }
    }

    node.callee->accept(*this);
    out_ << "(";
    for (size_t i = 0; i < node.args.size(); ++i) {
        if (i > 0)
            out_ << ", ";
        node.args[i]->accept(*this);
    }
    out_ << ")";
}

void Emitter::visit_array_literal_expr(ArrayLiteralExpr &node) {
    // Emit as GC-allocated array: ({ int* __arr = smelt_gc_alloc(sizeof(int) * N); __arr[0] = x; ...; __arr; })
    if (node.elements.empty()) {
        out_ << "NULL";
        return;
    }

    // Infer element type from first element
    std::string elem_type = "int";  // Default
    if (node.elements[0]) {
        std::string t = get_expr_type(node.elements[0]);
        if (t == "float" || t == "double") elem_type = "double";
        else if (t == "str" || t == "const char*") elem_type = "const char*";
        else if (t.find("*") != std::string::npos) {
            // Element is a pointer/array - use pointer type
            elem_type = t;
        }
    }

    out_ << "({ " << elem_type << "* __arr = (" << elem_type << "*)smelt_gc_alloc(sizeof(" << elem_type << ") * " << node.elements.size() << "); ";
    for (size_t i = 0; i < node.elements.size(); ++i) {
        out_ << "__arr[" << i << "] = ";
        node.elements[i]->accept(*this);
        out_ << "; ";
    }
    out_ << "__arr; })";
}

void Emitter::visit_map_literal_expr(MapLiteralExpr &node) {
    // Emit as GC-allocated map: ({ smelt_map_t* __map = smelt_map_new(16); smelt_map_set(__map, "key", value); ...; __map; })
    if (node.entries.empty()) {
        out_ << "smelt_map_new(16)";
        return;
    }

    out_ << "({ smelt_map_t* __map = smelt_map_new(16); ";
    for (size_t i = 0; i < node.entries.size(); ++i) {
        std::string key = node.entries[i].first;
        Expr* value = node.entries[i].second;

        // Check value type to determine set function
        std::string val_type = get_expr_type(value);
        if (val_type == "int") {
            // Integer value
            out_ << "smelt_map_set_int(__map, \"" << key << "\", ";
            value->accept(*this);
            out_ << "); ";
        } else {
            // Pointer value
            out_ << "smelt_map_set(__map, \"" << key << "\", ";
            value->accept(*this);
            out_ << "); ";
        }
    }
    out_ << "__map; })";
}

void Emitter::visit_lambda_expr(LambdaExpr &node) {
    // Lambda expressions - emit as inline function
    // For MVP, emit a simple function pointer placeholder
    // TODO: Full lambda support with closures
    indent();
    out_ << "/* lambda with " << node.params.size() << " params */ 0";
    // Note: body is StatementNode*, would need special handling for full impl
}

void Emitter::visit_block_stmt(BlockStmt &node) {
    // Only add scope markers for nested blocks in main function
    // Function bodies don't need separate scope tracking
    if (in_main_) {
        indent();
        out_ << "smelt_gc_scope_enter();\n";
    }

    indent();
    out_ << "{\n";
    indent_level_++;
    for (size_t i = 0; i < node.statements.size(); ++i) {
        node.statements[i]->accept(*this);
    }
    indent_level_--;
    indent();
    out_ << "}\n";

    if (in_main_) {
        indent();
        out_ << "smelt_gc_scope_exit();\n";
    }
}

void Emitter::visit_expr_stmt(ExprStmt &node) {
    indent();
    if (node.expression) {
        node.expression->accept(*this);
    }
    out_ << ";\n";
}

void Emitter::visit_return_stmt(ReturnStmt &node) {
    // Emit GC cleanup before return in main function
    if (in_main_) {
        indent();
        out_ << "smelt_gc_free_all();\n";
    }

    indent();
    if (node.value) {
        out_ << "return ";
        node.value->accept(*this);
        out_ << ";\n";
    } else {
        out_ << "return;\n";
    }
}

void Emitter::visit_var_decl(VarDecl &node) {
    indent();
    std::string type = node.type_name;
    std::string array_suffix = "";

    // Check for array type: extract [size] suffix
    size_t bracket = type.find('[');
    if (bracket != std::string::npos) {
        array_suffix = type.substr(bracket);
        type = type.substr(0, bracket);
    }

    // Type inference: if type is empty or default, infer from initializer
    // Also handle constructor-typed variables (type name without *)
    bool is_constructor_type = (type.size() > 0 && type[0] >= 'A' && type[0] <= 'Z' && instance_types_.count(type));

    if ((type.empty() || type == "int" || is_constructor_type) && node.initializer) {
        // Special handling for constructor calls: Person(...) or Person.new(...)
        if (CallExpr* call = dynamic_cast<CallExpr*>(node.initializer)) {
            std::string type_name = "";

            // Check for direct constructor: Person(...)
            if (VariableExpr* callee = dynamic_cast<VariableExpr*>(call->callee)) {
                std::string name = callee->name.lexeme;
                if (name.size() > 0 && name[0] >= 'A' && name[0] <= 'Z') {
                    type_name = name;
                }
            }
            // Check for constructor method: Person.new(...)
            else if (MemberExpr* member = dynamic_cast<MemberExpr*>(call->callee)) {
                if (member->property.lexeme == "new") {
                    if (VariableExpr* obj = dynamic_cast<VariableExpr*>(member->object)) {
                        std::string name = obj->name.lexeme;
                        if (name.size() > 0 && name[0] >= 'A' && name[0] <= 'Z') {
                            type_name = name;
                        }
                    }
                }
            }

            if (type_name != "") {
                // Constructors return by value, not pointer - use raw type name
                // Emit struct type directly (not pointer)
                out_ << type_name << " " << node.name.lexeme << array_suffix;
                if (node.initializer) {
                    out_ << " = ";
                    node.initializer->accept(*this);
                }
                out_ << ";\n";
                var_types_[node.name.lexeme] = type_name;
                return;
            }
        }
        // Special handling for array literals: already inferred as pointer type
        if (type.empty()) {
            type = get_expr_type(node.initializer);
        }
    }

    std::string c_type = to_c_type(type);
    out_ << c_type << " " << node.name.lexeme << array_suffix;
    if (node.initializer) {
        out_ << " = ";
        node.initializer->accept(*this);
    }
    out_ << ";\n";

    // Register pointer types with GC for scope-aware tracking
    if (c_type.find("*") != std::string::npos) {
        indent();
        out_ << "smelt_gc_register_var((void**)&" << node.name.lexeme << ");\n";
    }

    // Store C type for consistency
    var_types_[node.name.lexeme] = type.empty() ? "int" : to_c_type(type);
}

void Emitter::visit_const_decl(ConstDecl &node) {
    indent();
    out_ << "const ";
    std::string type = node.type_name;
    std::string c_type = to_c_type(type);
    out_ << c_type << " " << node.name.lexeme << " = ";
    node.value->accept(*this);
    out_ << ";\n";
}

void Emitter::visit_if_stmt(IfStmt &node) {
    indent();
    out_ << "if (";
    node.condition->accept(*this);
    out_ << ") ";

    if (dynamic_cast<BlockStmt *>(node.then_branch)) {
        out_ << "\n";
        node.then_branch->accept(*this);
    } else {
        out_ << "\n";
        indent_level_++;
        node.then_branch->accept(*this);
        indent_level_--;
    }

    if (node.else_branch) {
        indent();
        out_ << "else";
        if (dynamic_cast<IfStmt *>(node.else_branch)) {
            out_ << " ";
            node.else_branch->accept(*this);
        } else if (dynamic_cast<BlockStmt *>(node.else_branch)) {
            out_ << "\n";
            node.else_branch->accept(*this);
        } else {
            out_ << "\n";
            indent_level_++;
            node.else_branch->accept(*this);
            indent_level_--;
        }
    }
}

void Emitter::visit_match_stmt(MatchStmt &node) {
    // Emit as if/else chain
    indent();
    out_ << "{\n";
    indent_level_++;

    // Store subject in temp variable
    indent();
    out_ << "int _match_subject = ";
    node.subject->accept(*this);
    out_ << ";\n";

    for (size_t i = 0; i < node.arms.size(); ++i) {
        MatchArm* arm = node.arms[i];

        if (i == 0) {
            indent();
            out_ << "if (";
        } else {
            indent();
            out_ << "else if (";
        }

        // Check patterns (support wildcard "_" and multiple patterns)
        bool first_pattern = true;
        for (size_t j = 0; j < arm->patterns.size(); ++j) {
            Expr* pat = arm->patterns[j];

            // Check for wildcard (underscore stored as special literal)
            if (LiteralExpr* lit = dynamic_cast<LiteralExpr*>(pat)) {
                if (lit->value.type == TOK_UNDERSCORE || lit->value.lexeme == "_") {
                    out_ << "1";  // Always true for wildcard
                    first_pattern = true;
                    break;
                }
            }

            if (!first_pattern) out_ << " || ";
            out_ << "_match_subject == ";
            pat->accept(*this);
            first_pattern = false;
        }

        out_ << ") ";

        if (dynamic_cast<BlockStmt *>(arm->body)) {
            out_ << "\n";
            arm->body->accept(*this);
        } else {
            out_ << "\n";
            indent_level_++;
            arm->body->accept(*this);
            indent_level_--;
        }
    }

    indent_level_--;
    indent();
    out_ << "}\n";
}

void Emitter::visit_while_stmt(WhileStmt &node) {
    indent();
    out_ << "while (";
    node.condition->accept(*this);
    out_ << ") {\n";
    indent_level_++;

    if (node.body) {
        node.body->accept(*this);
    }

    indent_level_--;
    indent();
    out_ << "}\n";
}

void Emitter::visit_for_stmt(ForStmt& node) {
    indent();
    out_ << "for (";
    // Emit iterator declaration with init
    if (!node.iterator.lexeme.empty()) {
        out_ << "int " << node.iterator.lexeme;
        if (node.init) {
            out_ << " = ";
            node.init->accept(*this);
        }
    } else if (node.init) {
        node.init->accept(*this);
    }
    out_ << "; ";
    if (node.condition) node.condition->accept(*this);
    out_ << "; ";
    if (node.increment) node.increment->accept(*this);
    out_ << ") \n";
    if (node.body) node.body->accept(*this);
    else { indent(); out_ << "{}\n"; }
}

void Emitter::visit_break_stmt(BreakStmt&) {
    indent(); out_ << "break;\n";
}

void Emitter::visit_continue_stmt(ContinueStmt&) {
    indent(); out_ << "continue;\n";
}

void Emitter::visit_instance_decl(InstanceDecl& node) {
    // Register this as an instance type
    instance_types_.insert(node.name.lexeme);

    // Register fields in instance_fields_ registry
    std::vector<std::string> fields;

    indent(); out_ << "typedef struct " << node.name.lexeme << " {\n";
    indent_level_++;
    for (size_t i = 0; i < node.members.size(); ++i) {
        if (VarDecl* vd = dynamic_cast<VarDecl*>(node.members[i])) {
            indent();
            out_ << to_c_type(vd->type_name) << " " << vd->name.lexeme << ";\n";
            fields.push_back(vd->name.lexeme);
        }
    }
    indent_level_--;
    indent(); out_ << "} " << node.name.lexeme << ";\n\n";

    // Store field list in registry
    instance_fields_[node.name.lexeme] = fields;

    // Register field types in var_types_ for lookup during type inference
    for (size_t i = 0; i < node.members.size(); ++i) {
        if (VarDecl* vd = dynamic_cast<VarDecl*>(node.members[i])) {
            std::string field_key = node.name.lexeme + "." + vd->name.lexeme;
            var_types_[field_key] = vd->type_name;
        }
    }

    for (size_t i = 0; i < node.members.size(); ++i) {
        if (FuncDecl* fd = dynamic_cast<FuncDecl*>(node.members[i])) {
            // Emit constructor functions (new) as regular functions that return struct by value
            bool is_constructor = (fd->name.lexeme == "new");

            // Convert operator symbols to valid C function names
            std::string safe_name = fd->name.lexeme;
            bool is_operator = false;

            if (!is_constructor) {
                if (safe_name == "+") { safe_name = "add"; is_operator = true; }
                else if (safe_name == "-") { safe_name = "sub"; is_operator = true; }
                else if (safe_name == "*") { safe_name = "mul"; is_operator = true; }
                else if (safe_name == "/") { safe_name = "div"; is_operator = true; }
                else if (safe_name == "==") { safe_name = "eq"; is_operator = true; }
                else if (safe_name == "!=") { safe_name = "neq"; is_operator = true; }
                else if (safe_name == "<") { safe_name = "lt"; is_operator = true; }
                else if (safe_name == ">") { safe_name = "gt"; is_operator = true; }
                else if (safe_name == "<=") { safe_name = "le"; is_operator = true; }
                else if (safe_name == ">=") { safe_name = "ge"; is_operator = true; }
            }

            // Register method for type inference and operator overloading
            std::string method_key = node.name.lexeme + "_" + safe_name;
            func_types_[method_key] = fd->return_type;

            // Also register with operator symbol for lookup during binary expression emission
            if (is_operator) {
                std::string op_key = node.name.lexeme + "_" + fd->name.lexeme;
                func_types_[op_key] = fd->return_type;
            }

            std::string ret = to_c_type(fd->return_type);

            // Check if return type is an instance type
            bool returns_instance = instance_types_.count(fd->return_type) > 0;

            // For constructors, return struct by value (not pointer)
            // For other methods with instance return, return pointer
            if (is_constructor) {
                out_ << node.name.lexeme << " " << node.name.lexeme << "_new(";
            } else if (returns_instance) {
                out_ << ret << " " << node.name.lexeme << "_" << safe_name << "(";
            } else {
                out_ << ret << " " << node.name.lexeme << "_" << safe_name << "(";
            }

            for (size_t j = 0; j < fd->params.size(); ++j) {
                if (j > 0) out_ << ", ";
                std::string ptype = to_c_type(fd->params[j].type_name);
                std::string pname = fd->params[j].name.lexeme;

                // For constructors, don't emit 'self' parameter
                if (is_constructor && (fd->params[j].type_name == "self" || fd->params[j].type_name == node.name.lexeme)) {
                    continue;  // Skip self parameter in constructor
                }

                // Handle self parameter - use value type (not pointer) for MVP
                if (fd->params[j].type_name == "self" || fd->params[j].type_name == node.name.lexeme) {
                    ptype = node.name.lexeme;  // Value type, not pointer
                }
                // Handle other instance type parameters - also use value type
                else if (instance_types_.count(fd->params[j].type_name)) {
                    ptype = fd->params[j].type_name;  // Value type, not pointer
                }

                out_ << ptype << " " << pname;
                var_types_[pname] = ptype;
            }
            out_ << ") \n";
            if (fd->body) {
                // Emit function body
                out_ << "{\n";
                indent_level_++;

                // For constructors, create local return variable and self pointer
                if (is_constructor) {
                    indent();
                    out_ << node.name.lexeme << " __result;\n";
                    indent();
                    out_ << node.name.lexeme << "* self = &__result;\n";
                    indent();
                    out_ << "memset(self, 0, sizeof(__result));\n";
                    // Register self as pointer for constructor body
                    var_types_["self"] = node.name.lexeme + "*";
                } else {
                    // Register self as value type for method body
                    for (size_t j = 0; j < fd->params.size(); ++j) {
                        if (fd->params[j].type_name == "self") {
                            var_types_[fd->params[j].name.lexeme] = node.name.lexeme;
                        }
                    }
                }

                returns_instance_ = returns_instance && !is_constructor;
                fd->body->accept(*this);

                // For constructors, return the result
                if (is_constructor) {
                    indent();
                    out_ << "return __result;\n";
                    var_types_.erase("self");
                }

                indent_level_--;
                out_ << "}\n";
                returns_instance_ = false;
            } else {
                out_ << ";\n";
            }
            out_ << "\n";
        }
    }

    // Register field types in var_types_ for lookup during type inference
    for (size_t i = 0; i < node.members.size(); ++i) {
        if (VarDecl* vd = dynamic_cast<VarDecl*>(node.members[i])) {
            std::string field_key = node.name.lexeme + "." + vd->name.lexeme;
            var_types_[field_key] = vd->type_name;
        }
    }
}

void Emitter::visit_member_expr(MemberExpr& node) {
    // Check if this is module.function access (e.g., string.len, chat.server.run)
    // Collect all parts of the module path
    std::vector<std::string> parts;
    Expr* current = &node;
    while (MemberExpr* m = dynamic_cast<MemberExpr*>(current)) {
        parts.insert(parts.begin(), m->property.lexeme);
        current = m->object;
    }
    if (VariableExpr* var = dynamic_cast<VariableExpr*>(current)) {
        parts.insert(parts.begin(), var->name.lexeme);
    }

    // Check if any prefix is an imported module
    // e.g., for "chat.server.run", check "chat", "chat.server"
    std::string prefix;
    for (size_t i = 0; i < parts.size() - 1; ++i) {
        if (i > 0) prefix += ".";
        prefix += parts[i];
        if (imported_modules_.count(prefix)) {
            // Found imported module prefix, emit just the remaining parts
            // For "chat.server.run" with import "chat.server", emit "run"
            out_ << parts[parts.size() - 1];
            return;
        }
    }

    // Fallback: emit as regular member access
    if (VariableExpr* var = dynamic_cast<VariableExpr*>(node.object)) {
        std::string module_name = var->name.lexeme;
        if (imported_modules_.count(module_name)) {
            out_ << node.property.lexeme;
            return;
        }
    }

    // Regular instance member access
    node.object->accept(*this);
    std::string obj_type = get_expr_type(node.object);
    // Check if object type is an instance (pointer) or already has *
    bool is_pointer = obj_type.find("*") != std::string::npos;

    // For nested member access, check field type to determine . or ->
    if (MemberExpr* obj_member = dynamic_cast<MemberExpr*>(node.object)) {
        // Get the parent object's type
        std::string parent_type = get_expr_type(obj_member->object);
        if (parent_type.size() > 0 && parent_type[parent_type.size()-1] == '*') {
            std::string base_type = parent_type.substr(0, parent_type.size() - 1);
            // Look up the field type in var_types_
            std::string field_key = base_type + "." + obj_member->property.lexeme;
            if (var_types_.count(field_key)) {
                std::string field_type = var_types_[field_key];
                // If field is a struct (not pointer), use .
                if (!instance_types_.count(field_type) && field_type.find("*") == std::string::npos) {
                    out_ << "." << node.property.lexeme;
                    return;
                }
            }
        }
    }
    // Also check direct field access (e.g., p.pos where p is Particle*)
    else if (VariableExpr* var = dynamic_cast<VariableExpr*>(node.object)) {
        std::string var_type = get_expr_type(var);
        if (var_type.size() > 0 && var_type[var_type.size()-1] == '*') {
            // Object is a pointer, use ->
            out_ << "->" << node.property.lexeme;
            return;
        }
    }

    if (is_pointer) {
        out_ << "->" << node.property.lexeme;
    } else {
        out_ << "." << node.property.lexeme;
    }
}

void Emitter::visit_import_decl(ImportDecl &node) {
    // Track imported module name for member access resolution
    imported_modules_.insert(node.path);
    // Don't emit import declarations to C
}

void Emitter::visit_extern_block(ExternBlock &node) {
    // Emit #include for the header - function declarations come from the header
    std::string header = node.hdr;
    if (header.size() >= 2 && header[0] == '"' && header[header.size()-1] == '"') {
        header = header.substr(1, header.size() - 2);
    }
    out_ << "#include <" << header << ">\n";
}

void Emitter::visit_func_decl(FuncDecl &node) {
    // Skip main function - it will be emitted specially if there's an args block
    if (node.name.lexeme == "main" && has_args_) {
        return;
    }

    std::string ret = node.return_type;
    // Handle 'fn' as alias for 'void'
    if (ret == "fn") ret = "void";
    ret = to_c_type(ret);
    out_ << ret << " " << node.name.lexeme << "(";

    for (size_t i = 0; i < node.params.size(); ++i) {
        if (i > 0)
            out_ << ", ";
        out_ << to_c_type(node.params[i].type_name) << " "
             << node.params[i].name.lexeme;
        var_types_[node.params[i].name.lexeme] = node.params[i].type_name;
    }
    out_ << ") \n";
    if (node.body) {
        node.body->accept(*this);
    } else {
        out_ << ";\n";
    }
}

void Emitter::visit_args_decl(ArgsDecl &node) {
    has_args_ = true;

    // First pass: collect field info
    std::vector<std::pair<std::string, std::string> > fields;

    // Generate args struct (C-compatible, no initializers in struct def)
    out_ << "typedef struct {\n";
    for (size_t i = 0; i < node.fields.size(); ++i) {
        VarDecl* field = node.fields[i];
        out_ << "    " << to_c_type(field->type_name) << " " << field->name.lexeme << ";\n";
        fields.push_back(std::make_pair(field->name.lexeme, field->type_name));
        args_field_names_.insert(field->name.lexeme);
        args_field_types_[field->name.lexeme] = field->type_name;
    }
    out_ << "} Args;\n\n";

    // Generate args parsing function with defaults
    out_ << "Args parse_args(int argc, char** argv) {\n";
    out_ << "    Args args;\n";

    // Set defaults
    for (size_t i = 0; i < node.fields.size(); ++i) {
        VarDecl* field = node.fields[i];
        std::string field_type = field->type_name;
        out_ << "    args." << field->name.lexeme << " = ";

        if (field->initializer) {
            // Handle default value from initializer
            if (LiteralExpr* lit = dynamic_cast<LiteralExpr*>(field->initializer)) {
                if (lit->value.type == TOK_STRING) {
                    out_ << "\"" << lit->value.lexeme << "\"";
                } else if (lit->value.type == TOK_INT) {
                    out_ << lit->value.lexeme;
                } else if (lit->value.type == TOK_FLOAT) {
                    out_ << lit->value.lexeme;
                } else if (lit->value.type == TOK_KW_TRUE) {
                    out_ << "1";
                } else if (lit->value.type == TOK_KW_FALSE) {
                    out_ << "0";
                }
            }
        } else if (field_type == "str") {
            out_ << "\"\"";
        } else if (field_type == "int" || field_type == "i32") {
            out_ << "0";
        } else if (field_type == "bool") {
            out_ << "0";
        } else if (field_type == "float" || field_type == "f64") {
            out_ << "0.0";
        } else {
            out_ << "0";
        }
        out_ << ";\n";
    }

    out_ << "    int arg_i;\n";
    out_ << "    for (arg_i = 1; arg_i < argc; arg_i++) {\n";
    out_ << "        if (argv[arg_i][0] == '-') {\n";
    out_ << "            char* key = argv[arg_i] + 1;\n";

    for (size_t fi = 0; fi < fields.size(); ++fi) {
        std::string field_name = fields[fi].first;
        std::string field_type = fields[fi].second;
        if (fi == 0) {
            out_ << "            if ";
        } else {
            out_ << "            else if ";
        }
        out_ << "(strcmp(key, \"" << field_name << "\") == 0 && arg_i + 1 < argc) {\n";
        out_ << "                arg_i++;\n";
        if (field_type == "str") {
            out_ << "                args." << field_name << " = argv[arg_i];\n";
        } else if (field_type == "int" || field_type == "i32") {
            out_ << "                args." << field_name << " = atoi(argv[arg_i]);\n";
        } else if (field_type == "float" || field_type == "f64") {
            out_ << "                args." << field_name << " = atof(argv[arg_i]);\n";
        } else if (field_type == "bool") {
            out_ << "                args." << field_name << " = (strcmp(argv[arg_i], \"true\") == 0);\n";
        }
        out_ << "            }\n";
    }

    out_ << "        }\n";
    out_ << "    }\n";
    out_ << "    return args;\n";
    out_ << "}\n\n";
}

} // namespace smelt

#include "backend/emitter.hpp"
#include <cctype>

namespace smelt {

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

    // Strings are GC-managed pointers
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
        return to_c_type(base) + "*";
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
        return "void*";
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
            if (t == "f32") return "float";
            if (t == "f64") return "double";
            return t;
        }
        if (has_args_ && args_field_types_.count(var->name.lexeme)) {
            std::string t = args_field_types_[var->name.lexeme];
            if (t == "f32") return "float";
            if (t == "f64") return "double";
            return t;
        }
        if (instance_types_.count(var->name.lexeme)) {
            return to_c_type(var->name.lexeme);
        }
        if (var->name.lexeme.size() > 0 &&
            var->name.lexeme[0] >= 'a' && var->name.lexeme[0] <= 'z') {
            return "void*";
        }
        return "int";
    }
    if (CallExpr *call = dynamic_cast<CallExpr *>(expr)) {
        if (VariableExpr *v = dynamic_cast<VariableExpr *>(call->callee)) {
            if (instance_types_.count(v->name.lexeme)) {
                return to_c_type(v->name.lexeme);
            }
            if (func_types_.count(v->name.lexeme)) {
                std::string t = func_types_[v->name.lexeme];
                if (t == "f32") return "float";
                if (t == "f64") return "double";
                return t;
            }
            if (v->name.lexeme == "smelt_str_concat_raw" || v->name.lexeme == "smelt_str_eq_raw" ||
                v->name.lexeme == "smelt_str_format_int" || v->name.lexeme == "smelt_str_format_float" ||
                v->name.lexeme == "smelt_str_repeat" || v->name.lexeme == "smelt_str_pad_left" ||
                v->name.lexeme == "smelt_str_pad_right" || v->name.lexeme == "smelt_str_substr") {
                return "str";
            }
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
                if (t == "f32") return "float";
                if (t == "f64") return "double";
                return t;
            }
            if (m->property.lexeme == "format_int" || m->property.lexeme == "format_float" ||
                m->property.lexeme == "repeat" || m->property.lexeme == "pad_left" ||
                m->property.lexeme == "pad_right" || m->property.lexeme == "substr" ||
                m->property.lexeme == "left" || m->property.lexeme == "right" ||
                m->property.lexeme == "center" || m->property.lexeme == "trim") {
                return "str";
            }
        }
    }
    if (BinaryExpr *bin = dynamic_cast<BinaryExpr *>(expr)) {
        if (bin->op.type == TOK_LBRACKET) {
            std::string arr_type = get_expr_type(bin->left);
            if (arr_type.size() > 0 && arr_type[arr_type.size()-1] == '*') {
                return arr_type.substr(0, arr_type.size() - 1);
            }
        }
    }
    if (ArrayLiteralExpr *arr = dynamic_cast<ArrayLiteralExpr *>(expr)) {
        if (!arr->elements.empty() && arr->elements[0]) {
            std::string elem_type = get_expr_type(arr->elements[0]);
            return elem_type + "*";
        }
        return "int*";
    }
    if (dynamic_cast<MapLiteralExpr *>(expr)) {
        return "smelt_map_t*";
    }
    if (MemberExpr *m = dynamic_cast<MemberExpr *>(expr)) {
        std::string obj_type = get_expr_type(m->object);
        if (obj_type.size() > 0 && obj_type[obj_type.size()-1] == '*') {
            std::string base_type = obj_type.substr(0, obj_type.size() - 1);
            std::string field_key = base_type + "." + m->property.lexeme;
            if (var_types_.count(field_key)) {
                std::string field_type = var_types_[field_key];
                if (!instance_types_.count(field_type) && field_type.find("*") == std::string::npos) {
                    return to_c_type(field_type);
                }
            }
        }
    }
    if (BinaryExpr *bin = dynamic_cast<BinaryExpr *>(expr)) {
        if (bin->op.type == TOK_PLUS) {
            std::string lhs = get_expr_type(bin->left);
            std::string rhs = get_expr_type(bin->right);
            if (lhs == "str" || rhs == "str") return "str";
            if (lhs == "float" || rhs == "float") return "float";
            return "int";
        }
    }
    return "int";
}

} // namespace smelt

#include "frontend/parser.hpp"
#include <iostream>

namespace smelt {

Parser::Parser(const std::string& file_name, const std::vector<Token>& tokens, ErrorReporter& errors)
    : file_name_(file_name), tokens_(tokens), errors_(errors), pos_(0), panic_(false) {
    // Initialize with global scope
    scopes_.push_back(std::vector<std::string>());
}

ProgramNode* Parser::parse_program() {
    ProgramNode* program = new ProgramNode();
    while (!at_end()) {
        int start_pos = pos_;
        StatementNode* stmt = parse_top_level();
        if (stmt) {
            program->statements.push_back(stmt);
        }
        if (panic_) {
            synchronize();
        } else if (pos_ == start_pos) {
            advance();
        }
    }
    if (errors_.had_error()) return NULL; // Fail fast on error
    return program;
}

StatementNode* Parser::parse_top_level() {
    if (errors_.had_error()) return NULL; // Fail fast
    if (check(TOK_EOF)) return NULL;

    if (match(TOK_KW_IMPORT)) return parse_import_decl();

    // For now, skip complex declarations that we don't have AST for yet
    if (match(TOK_KW_MODULE)) { parse_module_decl(); return NULL; }
    if (match(TOK_KW_INSTANCE)) return parse_instance_decl();
    if (match(TOK_KW_EXTERN)) return parse_extern_block();
    if (match(TOK_KW_COMPTIME)) { parse_comptime_decl(); return NULL; }
    if (match(TOK_KW_ARGS)) return parse_args_block();

    // Const declaration: const NAME = value
    if (check(TOK_IDENT) && peek().lexeme == "const") {
        Token const_tok = advance();  // consume 'const'
        if (check(TOK_IDENT)) {
            Token name = advance();
            if (match(TOK_EQUAL)) {
                Expr* value = parse_expression();
                match(TOK_SEMICOLON);
                return new ConstDecl(name, "int", value);  // Type inference for const
            }
        }
    }

    // Variable or Function declaration?
    // Both start with a type.
    if (is_type_start()) {
        int save = pos_;
        std::string type_name = parse_type(); // consumes type tokens
        
        if (check(TOK_IDENT)) {
            Token name = advance();

            // Function declaration: Type Name ( ...
            if (check(TOK_LPAREN)) {
                return parse_func_decl_after_type_and_name(name, type_name, false);
            }
            
            // Variable declaration: Type Name = ... or Type Name;
            // Actually spec says: Type Name = Expr
            if (match(TOK_EQUAL)) {
                Expr* init = parse_expression();
                // Expect semicolon? Spec examples show inconsistent semicolon usage, 
                // but grammar usually implies statement end. 
                // Let's assume newline/semicolon handling or just optional for now if not strictly enforced.
                // But for robust parsing, let's look for semicolon or just continue.
                // The current lexer has semicolons.
                match(TOK_SEMICOLON); 
                return new VarDecl(name, type_name, init);
            }
            
            // Just declaration without init? int x;
            if (match(TOK_SEMICOLON)) {
                return new VarDecl(name, type_name, NULL);
            }

             // Backtrack if we can't decide, but we consumed type & name.
             // Actually, if it looks like a decl but isn't valid, it's an error.
             // But maybe it was an expression starting with an identifier that looked like a type?
             // "MyType" could be a variable name too.
             // For MVP, we assume strict separation or backtracking.
        }
        
        // If we consumed tokens but failed to match a decl structure, backtrack
        pos_ = save;
    }

    return parse_statement();
}

StatementNode* Parser::parse_statement() {
    if (match(TOK_KW_IF)) return parse_if_stmt();
    if (match(TOK_KW_WHILE)) return parse_while_stmt();
    if (match(TOK_KW_RETURN)) return parse_return_stmt();

    // Check for map literal: {key: value} or {"key": value}
    if (check(TOK_LBRACE)) {
        // Look ahead to see if this is a map literal
        int save_pos = pos_;
        advance();  // consume {
        bool is_map = false;
        if (check(TOK_STRING) || check(TOK_IDENT)) {
            // Check if followed by :
            int check_pos = pos_;
            advance();  // consume key
            if (check(TOK_COLON)) {
                is_map = true;
            }
            pos_ = check_pos;  // restore
        }
        pos_ = save_pos;  // restore

        if (is_map) {
            // Parse as expression statement with map literal
            Expr* expr = parse_expression();
            match(TOK_SEMICOLON);
            return new ExprStmt(expr);
        }

        // Not a map, parse as block
        if (match(TOK_LBRACE)) return parse_block();
    }

    if (match(TOK_LBRACE)) return parse_block();

    // Skip others for now
    if (match(TOK_KW_FOR)) return parse_for_stmt();
    if (match(TOK_KW_LOOP)) return parse_loop_stmt();
    if (match(TOK_KW_MATCH)) return parse_match_stmt();
    if (match(TOK_KW_BREAK)) return parse_break_stmt();
    if (match(TOK_KW_CONTINUE)) return parse_continue_stmt();

    return parse_var_or_expr_stmt();
}

BlockStmt* Parser::parse_block() {
    BlockStmt* block = new BlockStmt();
    push_scope();
    while (!check(TOK_RBRACE) && !at_end()) {
        int start_pos = pos_;
        StatementNode* stmt = parse_statement();
        if (stmt) block->statements.push_back(stmt);
        if (panic_) {
            synchronize();
        } else if (pos_ == start_pos) {
            advance();
        }
    }
    consume(TOK_RBRACE, "Expect '}' after block.");
    pop_scope();
    return block;
}

ImportDecl* Parser::parse_import_decl() {
    // import std.io
    // import std.io as io
    // import cmd.*
    if (!check(TOK_IDENT)) {
        error_here(peek(), "Expected module path after import.");
        return NULL;
    }

    std::string path;
    while (check(TOK_IDENT)) {
        if (!path.empty()) path += ".";
        path += advance().lexeme;
        if (match(TOK_DOT)) {
            // Check for wildcard
            if (check(TOK_STAR)) {
                path += ".*";
                advance();
                break;
            }
            continue;
        }
        else break;
    }

    std::string alias;
    // Check for "as"
    if (check(TOK_IDENT) && peek().lexeme == "as") {
        advance(); // consume "as"
        if (consume(TOK_IDENT, "Expect alias after 'as'.")) {
            alias = previous().lexeme;
        }
    }
    
    return new ImportDecl(path, alias);
}

// Placeholders
StatementNode* Parser::parse_module_decl() {
    if (!check(TOK_IDENT)) {
        error_here(peek(), "Expected module path after 'module'.");
        return NULL;
    }
    advance(); // consume first ident
    while (check(TOK_DOT)) {
        advance(); // consume dot
        if (check(TOK_IDENT)) {
            advance();
        } else {
            break;
        }
    }
    return NULL;
}
StatementNode* Parser::parse_extern_block() {
    // extern "header.h" { func declarations... }
    std::string header;
    if (check(TOK_STRING)) {
        header = peek().lexeme;
        advance();
    }

    std::vector<FuncDecl*> funcs;
    if (consume(TOK_LBRACE, "Expect '{'.")) {
        while (!at_end() && !check(TOK_RBRACE)) {
            // Parse function declaration: ret_type name(params)
            if (is_type_start()) {
                std::string ret_type = parse_type();
                if (check(TOK_IDENT)) {
                    Token name = advance();
                    if (check(TOK_LPAREN)) {
                        // Parse params
                        std::vector<FuncParam> params;
                        consume(TOK_LPAREN, "Expect '('.");
                        if (!check(TOK_RPAREN)) {
                            do {
                                std::string ptype = parse_type();
                                if (check(TOK_IDENT)) {
                                    Token pname = advance();
                                    params.push_back(FuncParam{ptype, pname});
                                }
                            } while (match(TOK_COMMA));
                        }
                        consume(TOK_RPAREN, "Expect ')'.");
                        funcs.push_back(new FuncDecl(name, params, ret_type, NULL));
                        continue;
                    } else {
                        // Variable declaration: type name
                        match(TOK_SEMICOLON);
                        funcs.push_back(new FuncDecl(name, std::vector<FuncParam>(), ret_type, NULL));
                        continue;
                    }
                }
            }
            // Skip unrecognized content
            if (!at_end() && !check(TOK_RBRACE)) advance();
        }
        consume(TOK_RBRACE, "Expect '}'.");
    }
    return new ExternBlock(header, funcs);
}
StatementNode* Parser::parse_instance_decl() {
    if (!check(TOK_IDENT)) {
        error_here(peek(), "Expect instance name.");
        return NULL;
    }
    Token name = advance();
    if (check(TOK_LT)) {
        while(!at_end() && !check(TOK_GT)) advance();
        match(TOK_GT);
    }
    
    std::vector<StatementNode*> members;
    if (consume(TOK_LBRACE, "Expect '{'.")) {
        while (!at_end() && !check(TOK_RBRACE)) {
            StatementNode* member = parse_member_decl();
            if (member) members.push_back(member);
        }
        consume(TOK_RBRACE, "Expect '}'.");
    }
    return new InstanceDecl(name, members);
}

StatementNode* Parser::parse_member_decl() {
    match(TOK_KW_PRIV); // ignore for now

    if (is_type_start()) {
        int save = pos_;

        std::string type_name = parse_type();

        // Check for operator method AFTER parsing type
        // Operators: + - * / % == != < > <= >=
        Token name;
        bool is_op = false;
        TokenType op_type = peek().type;
        if (op_type == TOK_PLUS || op_type == TOK_MINUS || op_type == TOK_SLASH ||
            op_type == TOK_PERCENT || op_type == TOK_EQEQ || op_type == TOK_NEQ ||
            op_type == TOK_LT || op_type == TOK_GT || op_type == TOK_LE || op_type == TOK_GE) {
            is_op = true;
            advance(); // consume the operator
            name = previous();
        } else if (op_type == TOK_STAR && check_next(TOK_LPAREN)) {
            // Special case: * could be operator or pointer suffix
            is_op = true;
            advance(); // consume the STAR
            name = previous();
        } else if (check(TOK_IDENT)) {
            name = advance();
        } else {
            // Not a valid member declaration, restore and skip
            pos_ = save;
            goto fallback;
        }

        if (check(TOK_LPAREN)) {
            return parse_func_decl_after_type_and_name(name, type_name, true);
        }
        // Just declaration (variable)
        if (match(TOK_SEMICOLON)) {
            // optional semi
        }
        return new VarDecl(name, type_name, NULL);
    }

fallback:
    // fallback skip
    while (!at_end() && !check(TOK_SEMICOLON) && !check(TOK_LBRACE) && !check(TOK_RBRACE)) advance();
    if (match(TOK_LBRACE)) {
        int depth = 1;
        while (depth > 0 && !at_end()) {
            if (check(TOK_LBRACE)) depth++;
            if (check(TOK_RBRACE)) depth--;
            advance();
        }
    } else {
        match(TOK_SEMICOLON);
    }
    return NULL;
}
StatementNode* Parser::parse_comptime_decl() {
     // skip block
    if (match(TOK_LBRACE)) {
        int depth = 1;
        while (depth > 0 && !at_end()) {
            if (check(TOK_LBRACE)) depth++;
            if (check(TOK_RBRACE)) depth--;
            advance();
        }
    }
    return NULL;
}
StatementNode* Parser::parse_args_block() {
    std::vector<VarDecl*> fields;
    if (consume(TOK_LBRACE, "Expect '{' after 'args'.")) {
        while (!at_end() && !check(TOK_RBRACE)) {
            // Parse variable declarations: type name = default
            if (is_type_start() || check(TOK_IDENT)) {
                int save = pos_;
                std::string type_name;
                bool has_type = false;

                if (is_type_start()) {
                    type_name = parse_type();
                    has_type = true;
                }

                if (check(TOK_IDENT)) {
                    Token name = advance();
                    std::string init_type = has_type ? type_name : "str"; // infer str for bare names

                    Expr* init = NULL;
                    if (match(TOK_EQUAL)) {
                        init = parse_expression();
                    }
                    match(TOK_SEMICOLON);
                    fields.push_back(new VarDecl(name, init_type, init));
                    continue;
                }
                pos_ = save;
            }
            // Skip unrecognized content
            if (!at_end() && !check(TOK_RBRACE)) {
                advance();
            }
        }
        consume(TOK_RBRACE, "Expect '}' after args block.");
    }
    return new ArgsDecl(fields);
}

// Helper to infer type from expression
static std::string infer_type_from_expr(Expr* expr) {
    if (!expr) return "int";

    if (LiteralExpr* lit = dynamic_cast<LiteralExpr*>(expr)) {
        if (lit->value.type == TOK_STRING) return "str";
        if (lit->value.type == TOK_INT) return "int";
        if (lit->value.type == TOK_FLOAT) return "float";
        if (lit->value.type == TOK_KW_TRUE || lit->value.type == TOK_KW_FALSE) return "bool";
        if (lit->value.type == TOK_KW_NULL) return "any";
    }

    if (BinaryExpr* bin = dynamic_cast<BinaryExpr*>(expr)) {
        if (bin->op.type == TOK_PLUS) {
            std::string lhs = infer_type_from_expr(bin->left);
            std::string rhs = infer_type_from_expr(bin->right);
            if (lhs == "str" || rhs == "str") return "str";
            if (lhs == "float" || rhs == "float") return "float";
            return "int";
        }
    }

    if (CallExpr* call = dynamic_cast<CallExpr*>(expr)) {
        // Check for direct constructor call: Person(...)
        if (VariableExpr* v = dynamic_cast<VariableExpr*>(call->callee)) {
            std::string name = v->name.lexeme;
            // Check if name starts with capital letter (convention for types)
            if (name.size() > 0 && name[0] >= 'A' && name[0] <= 'Z') {
                return name;
            }
        }
        // Check for constructor call: TypeName.new(...)
        if (MemberExpr* member = dynamic_cast<MemberExpr*>(call->callee)) {
            if (member->property.lexeme == "new") {
                // Infer type from object (e.g., Vec2 from Vec2.new)
                if (VariableExpr* obj = dynamic_cast<VariableExpr*>(member->object)) {
                    return obj->name.lexeme;
                }
            }
            // Check for module.function call (e.g., string.format_int)
            if (VariableExpr* obj = dynamic_cast<VariableExpr*>(member->object)) {
                std::string fname = member->property.lexeme;
                // String functions return str
                if (fname == "format_int" || fname == "format_float" ||
                    fname == "repeat" || fname == "pad_left" || fname == "pad_right" ||
                    fname == "substr" || fname == "left" || fname == "right" ||
                    fname == "center" || fname == "trim") {
                    return "str";
                }
            }
        }
        // Function return type inference for known functions
        if (VariableExpr* v = dynamic_cast<VariableExpr*>(call->callee)) {
            std::string fname = v->name.lexeme;
            // String functions return str
            if (fname == "format_int" || fname == "format_float" ||
                fname == "repeat" || fname == "pad_left" || fname == "pad_right" ||
                fname == "substr" || fname == "left" || fname == "right" ||
                fname == "center" || fname == "trim" ||
                fname == "smelt_str_format_int" || fname == "smelt_str_format_float" ||
                fname == "smelt_str_repeat" || fname == "smelt_str_pad_left" ||
                fname == "smelt_str_pad_right" || fname == "smelt_str_substr") {
                return "str";
            }
        }
        return "int";
    }

    if (ArrayLiteralExpr* arr = dynamic_cast<ArrayLiteralExpr*>(expr)) {
        // Infer array type from first element - return as pointer type
        if (!arr->elements.empty()) {
            std::string elem_type = infer_type_from_expr(arr->elements[0]);
            return elem_type + "*";
        }
        return "int*"; // default empty array
    }

    if (MapLiteralExpr* map = dynamic_cast<MapLiteralExpr*>(expr)) {
        // Maps are smelt_map_t*
        return "smelt_map_t*";
    }

    return "int"; // default
}

StatementNode* Parser::parse_var_or_expr_stmt() {
    // Could be "int x = 5;" or "x = 5;" or "func();"
    // "int x" handled in top_level? But this is statement level (inside block).
    // Spec says vars can be declared inside blocks.

    if (is_type_start()) {
        int save = pos_;
        // Check if this looks like an array/map access expression (ident followed by [)
        // If so, don't try to parse as type declaration
        bool is_expr_not_type = false;
        if (check(TOK_IDENT)) {
            int check_pos = pos_;
            advance();  // consume ident
            if (check(TOK_LBRACKET)) {
                // This is likely expr[index], not a type declaration
                is_expr_not_type = true;
            }
            pos_ = check_pos;  // Restore to ident
        }

        if (!is_expr_not_type) {
            std::string type_name = parse_type();
            if (check(TOK_IDENT)) {
                 Token name = advance();
                 // Check if variable already exists in scope
                 if (is_var_declared(name.lexeme)) {
                     // This is an assignment, not a declaration
                     pos_ = save;  // Backtrack
                     Expr* expr = parse_expression();
                     match(TOK_SEMICOLON);
                     return new ExprStmt(expr);
                 }
                 if (match(TOK_EQUAL)) {
                     Expr* init = parse_expression();
                     match(TOK_SEMICOLON);
                     declare_var(name.lexeme);
                     return new VarDecl(name, type_name, init);
                 }
                 match(TOK_SEMICOLON);
                 declare_var(name.lexeme);
                 return new VarDecl(name, type_name, NULL);
            }
        }
        pos_ = save;
    }

    Expr* expr = parse_expression();
    match(TOK_SEMICOLON);

    // Check if this is a bare assignment (x = expr) that should be a variable declaration
    if (BinaryExpr* bin = dynamic_cast<BinaryExpr*>(expr)) {
        if (bin->op.type == TOK_EQUAL) {
            if (VariableExpr* var = dynamic_cast<VariableExpr*>(bin->left)) {
                // Check if variable already exists
                if (is_var_declared(var->name.lexeme)) {
                    // This is an assignment to existing variable
                    return new ExprStmt(expr);
                }
                // This is "x = expr" - infer type and create VarDecl
                std::string inferred_type = infer_type_from_expr(bin->right);
                declare_var(var->name.lexeme);
                return new VarDecl(var->name, inferred_type, bin->right);
            }
        }
    }

    return new ExprStmt(expr);
}

ReturnStmt* Parser::parse_return_stmt() {
    Expr* val = NULL;
    if (!check(TOK_SEMICOLON) && !check(TOK_RBRACE)) {
        val = parse_expression();
    }
    match(TOK_SEMICOLON);
    return new ReturnStmt(val);
}

IfStmt* Parser::parse_if_stmt() {
    Expr* condition = parse_expression();
    if (!consume(TOK_LBRACE, "Expect '{' after if condition.")) return NULL;
    
    // Parse block content manually to wrap in StatementNode? 
    // Actually parse_block returns BlockStmt* which is a StatementNode*.
    // But I consumed LBRACE already? parse_block expects to consume LBRACE?
    // Let's check parse_block. "while (!check(TOK_RBRACE)..."
    // My parse_block implementation assumes LBRACE was NOT consumed? 
    // "if (match(TOK_LBRACE)) return parse_block();" in parse_statement implies it consumes it.
    // Wait, parse_statement: "if (match(TOK_LBRACE)) return parse_block();"
    // But parse_block logic:
    // "BlockStmt* block = new BlockStmt(); while (!check(TOK_RBRACE)... consume(TOK_RBRACE)"
    // It does NOT consume the opening brace.
    // So parse_statement consumes it THEN calls parse_block?
    // No, match(TOK_LBRACE) consumes it.
    // So parse_block starts AFTER the opening brace.
    // So here in parse_if_stmt, I consumed LBRACE. So I can call parse_block().
    
    // Wait, parse_statement consumes LBRACE then calls parse_block.
    // So parse_block should NOT expect LBRACE. Correct.
    
    BlockStmt* thenBranch = parse_block();
    StatementNode* elseBranch = NULL;
    
    if (match(TOK_KW_ELSE)) {
        if (match(TOK_KW_IF)) {
            elseBranch = parse_if_stmt();
        } else {
            if (consume(TOK_LBRACE, "Expect '{' after else.")) {
                elseBranch = parse_block();
            }
        }
    }
    
    return new IfStmt(condition, thenBranch, elseBranch);
}

WhileStmt* Parser::parse_while_stmt() {
    Expr* condition = parse_expression();
    if (consume(TOK_LBRACE, "Expect '{' after while condition.")) {
        BlockStmt* body = parse_block();
        return new WhileStmt(condition, body);
    }
    return NULL;
}

// Placeholders
StatementNode* Parser::parse_for_stmt() {
    if (!check(TOK_IDENT)) {
        error_here(peek(), "Expect iterator name.");
        return NULL;
    }
    Token iterator = advance();

    if (match(TOK_EQUAL)) {
        // C-style for: for i = 0; i < 10; i++
        Expr* init = parse_expression();
        consume(TOK_SEMICOLON, "Expect ';'.");
        Expr* condition = parse_expression();
        consume(TOK_SEMICOLON, "Expect ';'.");
        Expr* increment = parse_expression();

        BlockStmt* body = NULL;
        if (consume(TOK_LBRACE, "Expect '{'.")) {
            body = parse_block();
        }
        return new ForStmt(iterator, init, condition, increment, body);
    }

    // For-in-range: for i in 1..10 or for i in 1..=10
    if (match(TOK_KW_IN)) {
        Expr* start = parse_expression();

        bool inclusive = false;
        if (match(TOK_DOTDOTEQ)) {
            inclusive = true;
        } else if (!match(TOK_DOTDOT)) {
            error_here(peek(), "Expect '..' or '..=' after range start.");
            return NULL;
        }

        Expr* end = parse_expression();

        BlockStmt* body = NULL;
        if (consume(TOK_LBRACE, "Expect '{'.")) {
            body = parse_block();
        }

        // Create C-style for loop from range
        // for i in 1..10 => for i = 1; i < 10; i++
        // for i in 1..=10 => for i = 1; i <= 10; i++
        std::string end_op = inclusive ? "<=" : "<";

        // Create init expression: iterator = start
        BinaryExpr* init = new BinaryExpr(new VariableExpr(iterator), Token(TOK_EQUAL, "=", 0, 0), start);

        // Create condition expression: iterator < end or iterator <= end
        BinaryExpr* condition = new BinaryExpr(
            new VariableExpr(iterator),
            Token(inclusive ? TOK_LE : TOK_LT, end_op.c_str(), 0, 0),
            end
        );

        // Create increment expression: iterator++
        BinaryExpr* increment = new BinaryExpr(
            new VariableExpr(iterator),
            Token(TOK_PLUS_PLUS, "++", 0, 0),
            new LiteralExpr(Token(TOK_INT, "1", 0, 0))
        );

        return new ForStmt(iterator, init, condition, increment, body);
    }

    // iterator in collection fallback skip
    while(!at_end() && !check(TOK_LBRACE)) advance();
    if (match(TOK_LBRACE)) {
        int depth=1;
        while(depth>0 && !at_end()) {
            if(check(TOK_LBRACE)) depth++;
            if(check(TOK_RBRACE)) depth--;
            advance();
        }
    }
    return NULL;
}
StatementNode* Parser::parse_loop_stmt() {
     if (match(TOK_LBRACE)) {
        int depth=1;
        while(depth>0 && !at_end()) {
            if(check(TOK_LBRACE)) depth++;
            if(check(TOK_RBRACE)) depth--;
            advance();
        }
    }
    return NULL;
}
StatementNode* Parser::parse_match_stmt() {
    Expr* subject = parse_expression();

    if (!consume(TOK_LBRACE, "Expect '{' after match subject.")) {
        return NULL;
    }

    std::vector<MatchArm*> arms;

    while (!at_end() && !check(TOK_RBRACE)) {
        std::vector<Expr*> patterns;

        // Parse patterns (comma-separated for "1, 2 => ...")
        do {
            if (check(TOK_UNDERSCORE)) {
                // Wildcard pattern
                patterns.push_back(new LiteralExpr(advance()));
            } else {
                patterns.push_back(parse_expression());
            }
        } while (match(TOK_COMMA));

        if (!consume(TOK_FAT_ARROW, "Expect '=>' after match pattern.")) {
            break;
        }

        // Parse arm body (expression or block)
        StatementNode* body = NULL;
        if (check(TOK_LBRACE)) {
            body = parse_block();
        } else {
            Expr* expr = parse_expression();
            match(TOK_SEMICOLON);
            body = new ExprStmt(expr);
        }

        arms.push_back(new MatchArm(patterns, body));

        // Optional comma between arms
        match(TOK_COMMA);
    }

    consume(TOK_RBRACE, "Expect '}' after match arms.");

    return new MatchStmt(subject, arms);
}
StatementNode* Parser::parse_break_stmt() { match(TOK_SEMICOLON); return new BreakStmt(); }
StatementNode* Parser::parse_continue_stmt() { match(TOK_SEMICOLON); return new ContinueStmt(); }

FuncDecl* Parser::parse_func_decl_after_type_and_name(const Token& name, const std::string& type_name, bool allow_body_optional) {
    consume(TOK_LPAREN, "Expect '('.");

    std::vector<FuncParam> params = parse_param_list();
    consume(TOK_RPAREN, "Expect ')' after params.");
    
    BlockStmt* body = NULL;
    if (check(TOK_LBRACE)) {
        advance();
        body = parse_block();
    } else if (!allow_body_optional) {
        error_here(peek(), "Expect '{' before function body.");
    }
    
    return new FuncDecl(name, params, type_name, body);
}

std::string Parser::parse_type() {
    std::string t;
    if (match(TOK_STAR)) {
        t = "*";
        if (match(TOK_IDENT)) t += previous().lexeme;
    } else if (match(TOK_IDENT)) {
        t = previous().lexeme;
        // Handle 'fn' as alias for 'void' return type
        if (t == "fn") {
            t = "void";
        }
        while (match(TOK_DOT)) {
            t += ".";
            if (consume(TOK_IDENT, "Expect identifier after '.' in type name.")) {
                t += previous().lexeme;
            }
        }
    }
    
    // Suffixes: [], *
    // "int[]" or "int*"
    // also "int?"
    // And generics "List<T>"
    
    if (match(TOK_LT)) {
        t += "<";
        // primitive generic parsing
        while(!at_end() && !check(TOK_GT)) {
            t += advance().lexeme; 
        }
        if (match(TOK_GT)) t += ">";
    }

    parse_type_suffixes(t);
    return t;
}

void Parser::parse_type_suffixes(std::string& base) {
    while (true) {
        if (match(TOK_LBRACKET)) {
            // Check for map<K,V> syntax
            if (base == "map") {
                // Parse map<K,V>
                std::string key_type = parse_type();
                consume(TOK_COMMA, "Expect ',' in map type.");
                std::string val_type = parse_type();
                consume(TOK_RBRACKET, "Expect ']' after map type parameters.");
                base = "map_" + key_type + "_" + val_type;
            } else {
                // Array syntax: T[] or T[N]
                base += "[";
                if (match(TOK_INT)) {
                    base += previous().lexeme;
                }
                base += "]";
                consume(TOK_RBRACKET, "Expect ']'.");
            }
        } else if (match(TOK_QUESTION)) {
            base += "?";
        } else if (match(TOK_STAR)) {
            base += "*";
        } else {
            break;
        }
    }
}

bool Parser::parse_generic_params() {
    // Placeholder
    return true;
}

std::vector<FuncParam> Parser::parse_param_list() {
    std::vector<FuncParam> params;
    if (!check(TOK_RPAREN)) {
        do {
            // Special case: "self" parameter in instance methods has implicit type
            if (check(TOK_IDENT) && peek().lexeme == "self") {
                Token self_tok = advance();
                FuncParam p;
                p.type_name = "self";  // implicit type resolved later
                p.name = self_tok;
                params.push_back(p);
            } else {
                std::string type = parse_type();
                if (consume(TOK_IDENT, "Expect param name.")) {
                    Token name = previous();
                    FuncParam p;
                    p.type_name = type;
                    p.name = name;
                    params.push_back(p);
                }
            }

            // default args? " = expr"
            if (match(TOK_EQUAL)) {
                 parse_expression(); // ignore default value for now
            }

            if (check(TOK_COMMA)) {
                // continue
            } else if (!check(TOK_RPAREN)) {
                // continue
            }
        } while (match(TOK_COMMA));
    }
    return params;
}

// Expr parsing
Expr* Parser::parse_expression() {
    return parse_assignment();
}

Expr* Parser::parse_assignment() {
    Expr* expr = parse_logic_or();
    if (match(TOK_EQUAL)) {
        Token equals = previous();
        Expr* value = parse_assignment();
        // Check if expr is valid assignment target?
        // For MVP, just wrap it. 
        // Wait, AST doesn't have AssignmentExpr?
        // Usually Assignment is BinaryExpr with special handling or separate node.
        // My AST has BinaryExpr. "x = 5" can be BinaryExpr("=", x, 5).
        return new BinaryExpr(expr, equals, value);
    }
    return expr;
}

Expr* Parser::parse_logic_or() {
    Expr* expr = parse_logic_and();
    while (check(TOK_IDENT) && peek().lexeme == "or") {
        Token op = advance(); // "or"
        // Actually, current tokenizer does not have TOK_KW_OR, so it is IDENT "or".
        // But for AST, we want a Token. We can use the IDENT token.
        // Or better, fix tokenizer later.
        Expr* right = parse_logic_and();
        expr = new BinaryExpr(expr, op, right);
    }
    return expr;
}

Expr* Parser::parse_logic_and() {
    Expr* expr = parse_equality();
    while (check(TOK_IDENT) && peek().lexeme == "and") {
        Token op = advance();
        Expr* right = parse_equality();
        expr = new BinaryExpr(expr, op, right);
    }
    return expr;
}

Expr* Parser::parse_equality() {
    Expr* expr = parse_comparison();
    while (match(TOK_EQEQ) || match(TOK_NEQ)) {
        Token op = previous();
        Expr* right = parse_comparison();
        expr = new BinaryExpr(expr, op, right);
    }
    return expr;
}

Expr* Parser::parse_comparison() {
    Expr* expr = parse_term();
    while (match(TOK_LT) || match(TOK_LE) || match(TOK_GT) || match(TOK_GE)) {
        Token op = previous();
        Expr* right = parse_term();
        expr = new BinaryExpr(expr, op, right);
    }
    return expr;
}

Expr* Parser::parse_term() {
    Expr* expr = parse_factor();
    while (match(TOK_PLUS) || match(TOK_MINUS)) {
        Token op = previous();
        Expr* right = parse_factor();
        expr = new BinaryExpr(expr, op, right);
    }
    return expr;
}

Expr* Parser::parse_factor() {
    Expr* expr = parse_unary();
    while (match(TOK_STAR) || match(TOK_SLASH) || match(TOK_PERCENT)) {
        Token op = previous();
        Expr* right = parse_unary();
        expr = new BinaryExpr(expr, op, right);
    }
    return expr;
}

Expr* Parser::parse_unary() {
    if (match(TOK_BANG) || match(TOK_MINUS)) {
        Token op = previous();
        Expr* right = parse_unary();
        return new UnaryExpr(op, right);
    }
    return parse_postfix();
}

Expr* Parser::parse_postfix() {
    Expr* expr = parse_primary();
    while (true) {
        if (match(TOK_LPAREN)) {
            std::vector<Expr*> args;
            std::vector<std::string> arg_names;
            if (!check(TOK_RPAREN)) {
                do {
                    // Check for named argument: name: value
                    std::string arg_name = "";
                    if (check(TOK_IDENT)) {
                        int save_pos = pos_;
                        advance();
                        if (check(TOK_COLON)) {
                            // This is a named argument
                            arg_name = previous().lexeme;
                            advance();  // consume ':'
                        } else {
                            // Not a named argument, restore position
                            pos_ = save_pos;
                        }
                    }
                    args.push_back(parse_expression());
                    arg_names.push_back(arg_name);
                } while (match(TOK_COMMA));
            }
            consume(TOK_RPAREN, "Expect ')' after arguments.");
            expr = new CallExpr(expr, args, arg_names);
        } else if (match(TOK_DOT)) {
            if (consume(TOK_IDENT, "Expect property name after '.'.")) {
                Token name = previous();
                expr = new MemberExpr(expr, name);
            }
        } else if (match(TOK_LBRACKET)) {
             Expr* index = parse_expression();
             consume(TOK_RBRACKET, "Expect ']'.");
             // Array access: expr[index]
             expr = new BinaryExpr(expr, Token(TOK_LBRACKET, "[", 0, 0), index);
        } else if (match(TOK_PLUS_PLUS)) {
            // Postfix increment: expr++
            expr = new BinaryExpr(expr, Token(TOK_PLUS_PLUS, "++", 0, 0), new LiteralExpr(Token(TOK_INT, "1", 0, 0)));
        } else if (match(TOK_MINUS_MINUS)) {
            // Postfix decrement: expr--
            expr = new BinaryExpr(expr, Token(TOK_MINUS_MINUS, "--", 0, 0), new LiteralExpr(Token(TOK_INT, "1", 0, 0)));
        } else {
            break;
        }
    }
    return expr;
}

Expr* Parser::parse_primary() {
    if (match(TOK_KW_FALSE)) return new LiteralExpr(previous());
    if (match(TOK_KW_TRUE)) return new LiteralExpr(previous());
    if (match(TOK_KW_NULL)) return new LiteralExpr(previous());

    if (match(TOK_INT)) return new LiteralExpr(previous());
    if (match(TOK_FLOAT)) return new LiteralExpr(previous());
    if (match(TOK_STRING)) return new LiteralExpr(previous());

    // Special case: "args" keyword can be used as a variable in expressions
    if (match(TOK_KW_ARGS)) {
        Token t = previous();
        t.type = TOK_IDENT;  // treat as identifier for member access
        return new VariableExpr(t);
    }

    if (match(TOK_IDENT)) return new VariableExpr(previous());

    if (match(TOK_LPAREN)) {
        // Could be grouping expr or lambda
        // Save position to backtrack if needed
        int save_pos = pos_;

        // Try to parse as lambda: look for -> after closing )
        // Skip to find -> after the params
        int paren_depth = 1;
        bool found_arrow = false;
        while (pos_ < (int)tokens_.size()) {
            if (tokens_[pos_].type == TOK_LPAREN) paren_depth++;
            else if (tokens_[pos_].type == TOK_RPAREN) {
                paren_depth--;
                if (paren_depth == 0) {
                    // Found closing ), now look for ->
                    pos_++;
                    // Skip whitespace/comments (tokens are already filtered)
                    if (pos_ < (int)tokens_.size() && tokens_[pos_].type == TOK_ARROW) {
                        found_arrow = true;
                    }
                    break;
                }
            }
            pos_++;
        }

        if (found_arrow) {
            // It's a lambda
            pos_ = save_pos;  // Restore position
            Expr* lambda = parse_lambda();
            if (lambda) return lambda;
        }

        // Not a lambda, parse as grouping expr
        pos_ = save_pos;
        Expr* expr = parse_expression();
        consume(TOK_RPAREN, "Expect ')' after expression.");
        return expr; // Grouping expr - AST doesn't have it, just return inner
    }

    // Array literal: [1, 2, 3]
    if (match(TOK_LBRACKET)) {
        std::vector<Expr*> elements;
        if (!check(TOK_RBRACKET)) {
            do {
                elements.push_back(parse_expression());
            } while (match(TOK_COMMA));
        }
        consume(TOK_RBRACKET, "Expect ']' after array literal.");
        return new ArrayLiteralExpr(elements);
    }

    // Map literal: {"key": value, ...}
    if (match(TOK_LBRACE)) {
        MapLiteralExpr* map_expr = new MapLiteralExpr();
        if (!check(TOK_RBRACE)) {
            do {
                // Parse key (must be string or identifier)
                std::string key;
                if (check(TOK_STRING)) {
                    advance();
                    // Lexer already strips quotes, use lexeme as-is
                    key = previous().lexeme;
                } else if (check(TOK_IDENT)) {
                    advance();
                    key = previous().lexeme;
                } else {
                    error_here(peek(), "Expect string or identifier as map key.");
                    break;
                }

                // Expect colon
                consume(TOK_COLON, "Expect ':' after map key.");

                // Parse value
                Expr* value = parse_expression();
                map_expr->entries.push_back(std::make_pair(key, value));
            } while (match(TOK_COMMA));
        }
        consume(TOK_RBRACE, "Expect '}' after map literal.");
        return map_expr;
    }

    error_here(peek(), "Expect expression.");
    return NULL;
}

// Helpers
bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}
bool Parser::check(TokenType type) const {
    if (at_end()) return false;
    return peek().type == type;
}
bool Parser::check_next(TokenType type) const {
    if (pos_ + 1 >= (int)tokens_.size()) return false;
    return tokens_[pos_ + 1].type == type;
}
bool Parser::check_n(TokenType type, int n) const {
    if (pos_ + n >= (int)tokens_.size()) return false;
    return tokens_[pos_ + n].type == type;
}
bool Parser::consume(TokenType type, const char* msg) {
    if (check(type)) {
        advance();
        return true;
    }
    error_here(peek(), msg);
    return false;
}
const Token& Parser::advance() {
    if (!at_end()) pos_++;
    return previous();
}
const Token& Parser::peek() const {
    return tokens_[pos_];
}
const Token& Parser::previous() const {
    return tokens_[pos_ - 1];
}
bool Parser::at_end() const {
    return peek().type == TOK_EOF;
}
void Parser::error_here(const Token& t, const char* msg) {
    if (panic_) return;
    panic_ = true;
    errors_.error(file_name_, t.line, t.col, msg);
}
void Parser::synchronize() {
    panic_ = false;
    if (at_end()) return;
    advance();
    while (!at_end()) {
        if (previous().type == TOK_SEMICOLON) return;
        switch (peek().type) {
            case TOK_KW_IF:
            case TOK_KW_WHILE:
            case TOK_KW_FOR:
            case TOK_KW_RETURN:
            case TOK_KW_MODULE:
            case TOK_KW_IMPORT:
                return;
            default:
                advance();
        }
    }
}

// Stubs for things declared in HPP but not implemented fully or removed from HPP in my thought but maybe not in file write
// I removed them from HPP if I didn't use them, but let's check what I wrote to HPP.
// I wrote "StatementNode* parse_module_decl();" etc.
// I implemented them above.

// Helpers needed
bool Parser::is_type_start() const {
    TokenType t = peek().type;
    return t == TOK_IDENT || t == TOK_STAR; 
}

bool Parser::is_literal(const Token& t) const {
    return t.type == TOK_INT || t.type == TOK_FLOAT || t.type == TOK_STRING || 
           t.type == TOK_KW_TRUE || t.type == TOK_KW_FALSE || t.type == TOK_KW_NULL;
}
bool Parser::is_ident_lexeme(const Token& t, const char* s) const {
    return t.type == TOK_IDENT && t.lexeme == s;
}

// Unused stub impls to satisfy linker if HPP declared them
// looks_like_generic_args, parse_lambda, parse_match_pattern
bool Parser::looks_like_generic_args() const { return false; }

Expr* Parser::parse_lambda() {
    // Lambda: (params) -> body
    // Note: Opening '(' has already been consumed by caller

    std::vector<FuncParam> params;
    if (!check(TOK_RPAREN)) {
        // Parse parameters
        do {
            // Check for optional type - only if followed by another identifier (type name)
            // or if it's a known type keyword
            std::string type = "int";  // Default type
            TokenType next = peek().type;
            TokenType after = (pos_ + 1 < (int)tokens_.size()) ? tokens_[pos_ + 1].type : TOK_EOF;

            // Type is present if:
            // 1. It's a type keyword (int, f32, str, etc.) followed by identifier
            // 2. It's an identifier followed by another identifier (qualified type name)
            bool has_type = false;
            if (next == TOK_STAR) {
                has_type = true;  // Pointer type
            } else if (next == TOK_IDENT && after == TOK_IDENT) {
                has_type = true;  // Qualified type name like "math.Vec2"
            } else if (is_type_start() && after == TOK_IDENT) {
                // Check if this looks like a type (identifier followed by identifier)
                // vs a parameter name (identifier followed by , or ))
                has_type = true;
            }

            if (has_type) {
                type = parse_type();
            }

            if (!check(TOK_IDENT)) {
                error_here(peek(), "Expect parameter name.");
                return NULL;
            }
            Token name = advance();

            params.push_back(FuncParam(type, name));
        } while (match(TOK_COMMA));
    }

    if (!consume(TOK_RPAREN, "Expect ')' after parameters.")) {
        return NULL;
    }

    if (!consume(TOK_ARROW, "Expect '->' after lambda parameters.")) {
        return NULL;
    }

    // Parse body - can be expression or block
    StatementNode* body = NULL;
    std::string return_type = "int";

    if (match(TOK_LBRACE)) {
        // Block body - put back the LBRACE and parse block
        pos_--;
        body = parse_block();
    } else {
        // Expression body - wrap in ExprStmt
        Expr* expr = parse_expression();
        body = new ExprStmt(expr);
    }

    return new LambdaExpr(params, body, return_type);
}

bool Parser::parse_match_pattern() { return false; }

bool Parser::is_assignment_op(const Token& t) const {
    return t.type == TOK_EQUAL;
    // +=, -= etc not handled in AST yet
}

void Parser::push_scope() {
    scopes_.push_back(std::vector<std::string>());
}

void Parser::pop_scope() {
    if (!scopes_.empty()) {
        scopes_.pop_back();
    }
}

void Parser::declare_var(const std::string& name) {
    if (!scopes_.empty()) {
        scopes_.back().push_back(name);
    }
}

bool Parser::is_var_declared(const std::string& name) const {
    for (int i = (int)scopes_.size() - 1; i >= 0; --i) {
        const std::vector<std::string>& scope = scopes_[i];
        for (size_t j = 0; j < scope.size(); ++j) {
            if (scope[j] == name) {
                return true;
            }
        }
    }
    return false;
}

} // namespace smelt

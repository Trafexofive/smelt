module json

// ============================================================================
// Smelt Standard Library - JSON Module (Simplified)
// Basic JSON parsing - strings only for MVP
// ============================================================================

// Simple JSON value - just strings for MVP
instance JsonValue {
    str type
    str string_val
    f64 number_val
    bool bool_val
}

// Constructor functions
JsonValue json_null() {
    v = JsonValue.new()
    v.type = "null"
    return v
}

JsonValue json_bool(bool b) {
    v = JsonValue.new()
    v.type = "bool"
    v.bool_val = b
    return v
}

JsonValue json_number(f64 n) {
    v = JsonValue.new()
    v.type = "number"
    v.number_val = n
    return v
}

JsonValue json_string(str s) {
    v = JsonValue.new()
    v.type = "string"
    v.string_val = s
    return v
}

// Accessor functions
str json_as_string(JsonValue v) {
    if v.type == "string" {
        return v.string_val
    }
    return ""
}

int json_as_int(JsonValue v) {
    if v.type == "number" {
        return v.number_val as int
    }
    return 0
}

f64 json_as_float(JsonValue v) {
    if v.type == "number" {
        return v.number_val
    }
    return 0.0
}

bool json_as_bool(JsonValue v) {
    if v.type == "bool" {
        return v.bool_val
    }
    return false
}

// JSON Parser
instance JsonParser {
    str source
    int pos
}

JsonParser json_parser_new(str src) {
    p = JsonParser.new()
    p.source = src
    return p
}

void json_parser_skip_ws(JsonParser parser) {
    while parser.pos < parser.source.len() {
        c = parser.source[parser.pos]
        if c == 32 or c == 9 or c == 10 or c == 13 {
            parser.pos = parser.pos + 1
        } else if c == 47 {
            if parser.pos + 1 < parser.source.len() {
                next = parser.source[parser.pos + 1]
                if next == 47 {
                    while parser.pos < parser.source.len() and parser.source[parser.pos] != 10 {
                        parser.pos = parser.pos + 1
                    }
                } else if next == 42 {
                    parser.pos = parser.pos + 2
                    while parser.pos + 1 < parser.source.len() {
                        if parser.source[parser.pos] == 42 and parser.source[parser.pos + 1] == 47 {
                            parser.pos = parser.pos + 2
                            break
                        }
                        parser.pos = parser.pos + 1
                    }
                } else {
                    break
                }
            } else {
                break
            }
        } else {
            break
        }
    }
}

JsonValue json_parser_parse(JsonParser parser) {
    json_parser_skip_ws(parser)
    
    if parser.pos >= parser.source.len() {
        return json_null()
    }
    
    c = parser.source[parser.pos]
    
    if c == 110 {
        if parser.source.substr(parser.pos, 4) == "null" {
            parser.pos = parser.pos + 4
            return json_null()
        }
    }
    
    if c == 116 {
        if parser.source.substr(parser.pos, 4) == "true" {
            parser.pos = parser.pos + 4
            return json_bool(true)
        }
    }
    
    if c == 102 {
        if parser.source.substr(parser.pos, 5) == "false" {
            parser.pos = parser.pos + 5
            return json_bool(false)
        }
    }
    
    if c == 34 {
        return json_parser_parse_string(parser)
    }
    
    if (c >= 48 and c <= 57) or c == 45 {
        return json_parser_parse_number(parser)
    }
    
    return json_null()
}

JsonValue json_parser_parse_string(JsonParser parser) {
    parser.pos = parser.pos + 1
    start = parser.pos
    
    while parser.pos < parser.source.len() {
        c = parser.source[parser.pos]
        if c == 92 {
            parser.pos = parser.pos + 2
        } else if c == 34 {
            result = parser.source.substr(start, parser.pos - start)
            parser.pos = parser.pos + 1
            return json_string(result)
        } else {
            parser.pos = parser.pos + 1
        }
    }
    
    return json_string("")
}

JsonValue json_parser_parse_number(JsonParser parser) {
    start = parser.pos
    
    if parser.pos < parser.source.len() and parser.source[parser.pos] == 45 {
        parser.pos = parser.pos + 1
    }
    
    while parser.pos < parser.source.len() and parser.source[parser.pos] >= 48 and parser.source[parser.pos] <= 57 {
        parser.pos = parser.pos + 1
    }
    
    is_float = false
    
    if parser.pos < parser.source.len() and parser.source[parser.pos] == 46 {
        is_float = true
        parser.pos = parser.pos + 1
        while parser.pos < parser.source.len() and parser.source[parser.pos] >= 48 and parser.source[parser.pos] <= 57 {
            parser.pos = parser.pos + 1
        }
    }
    
    if parser.pos < parser.source.len() {
        e = parser.source[parser.pos]
        if e == 101 or e == 69 {
            is_float = true
            parser.pos = parser.pos + 1
            if parser.pos < parser.source.len() {
                sign = parser.source[parser.pos]
                if sign == 43 or sign == 45 {
                    parser.pos = parser.pos + 1
                }
            }
            while parser.pos < parser.source.len() and parser.source[parser.pos] >= 48 and parser.source[parser.pos] <= 57 {
                parser.pos = parser.pos + 1
            }
        }
    }
    
    num_str = parser.source.substr(start, parser.pos - start)
    
    if is_float {
        return json_number(parse_float(num_str))
    } else {
        return json_number(parse_float(num_str))
    }
}

// High-level API
JsonValue parse(str json_str) {
    parser = json_parser_new(json_str)
    return json_parser_parse(parser)
}

// Extract value from simple JSON object {"key": "value"}
str json_get_string(str json, str key) {
    search_key = "\"" + key + "\":"
    pos = 0
    found = false
    
    // Find key
    while pos < json.len() - search_key.len() {
        if json.substr(pos, search_key.len()) == search_key {
            found = true
            pos = pos + search_key.len()
            break
        }
        pos = pos + 1
    }
    
    if !found {
        return ""
    }
    
    // Skip whitespace
    while pos < json.len() and (json[pos] == 32 or json[pos] == 9 or json[pos] == 10) {
        pos = pos + 1
    }
    
    // Check for string value
    if pos < json.len() and json[pos] == 34 {
        pos = pos + 1
        start = pos
        while pos < json.len() and json[pos] != 34 {
            if json[pos] == 92 {
                pos = pos + 2
            } else {
                pos = pos + 1
            }
        }
        return json.substr(start, pos - start)
    }
    
    // Check for number value
    num_start = pos
    while pos < json.len() and ((json[pos] >= 48 and json[pos] <= 57) or json[pos] == 46 or json[pos] == 45) {
        pos = pos + 1
    }
    if pos > num_start {
        return json.substr(num_start, pos - num_start)
    }
    
    return ""
}

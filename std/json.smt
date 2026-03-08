module json

// ============================================================================
// Smelt Standard Library - JSON Module
// JSON parsing and generation
// ============================================================================

// JSON value types
instance JsonValue {
    str type
    str string_val
    f64 number_val
    bool bool_val
    JsonValue[] array_val
    str[] object_keys
    JsonValue[] object_values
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

JsonValue json_int(int n) {
    v = JsonValue.new()
    v.type = "number"
    v.number_val = n as f64
    return v
}

JsonValue json_string(str s) {
    v = JsonValue.new()
    v.type = "string"
    v.string_val = s
    return v
}

JsonValue json_array(JsonValue[] items) {
    v = JsonValue.new()
    v.type = "array"
    v.array_val = items
    return v
}

JsonValue json_object(str[] keys, JsonValue[] values) {
    v = JsonValue.new()
    v.type = "object"
    v.object_keys = keys
    v.object_values = values
    return v
}

// Accessor functions
JsonValue json_get(JsonValue obj, str key) {
    if obj.type != "object" {
        return json_null()
    }
    for i in 0..obj.object_keys.len() {
        if obj.object_keys[i] == key {
            return obj.object_values[i]
        }
    }
    return json_null()
}

JsonValue json_at(JsonValue arr, int index) {
    if arr.type != "array" {
        return json_null()
    }
    if index < 0 or index >= arr.array_val.len() {
        return json_null()
    }
    return arr.array_val[index]
}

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

int json_len(JsonValue v) {
    if v.type == "array" {
        return v.array_val.len()
    }
    if v.type == "object" {
        return v.object_keys.len()
    }
    return 0
}

bool json_has(JsonValue obj, str key) {
    if obj.type != "object" {
        return false
    }
    for i in 0..obj.object_keys.len() {
        if obj.object_keys[i] == key {
            return true
        }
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

void json_parser_skip_ws(JsonParser p) {
    while p.pos < p.source.len() {
        c = p.source[p.pos]
        if c == 32 or c == 9 or c == 10 or c == 13 {
            p.pos = p.pos + 1
        } else if c == 47 {
            if p.pos + 1 < p.source.len() {
                next = p.source[p.pos + 1]
                if next == 47 {
                    while p.pos < p.source.len() and p.source[p.pos] != 10 {
                        p.pos = p.pos + 1
                    }
                } else if next == 42 {
                    p.pos = p.pos + 2
                    while p.pos + 1 < p.source.len() {
                        if p.source[p.pos] == 42 and p.source[p.pos + 1] == 47 {
                            p.pos = p.pos + 2
                            break
                        }
                        p.pos = p.pos + 1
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

JsonValue json_parser_parse(JsonParser p) {
    json_parser_skip_ws(p)
    
    if p.pos >= p.source.len() {
        return json_null()
    }
    
    c = p.source[p.pos]
    
    if c == 110 {
        if p.source.substr(p.pos, 4) == "null" {
            p.pos = p.pos + 4
            return json_null()
        }
    }
    
    if c == 116 {
        if p.source.substr(p.pos, 4) == "true" {
            p.pos = p.pos + 4
            return json_bool(true)
        }
    }
    
    if c == 102 {
        if p.source.substr(p.pos, 5) == "false" {
            p.pos = p.pos + 5
            return json_bool(false)
        }
    }
    
    if c == 34 {
        return json_parser_parse_string(p)
    }
    
    if (c >= 48 and c <= 57) or c == 45 {
        return json_parser_parse_number(p)
    }
    
    if c == 91 {
        return json_parser_parse_array(p)
    }
    
    if c == 123 {
        return json_parser_parse_object(p)
    }
    
    return json_null()
}

JsonValue json_parser_parse_string(JsonParser p) {
    p.pos = p.pos + 1
    start = p.pos
    
    while p.pos < p.source.len() {
        c = p.source[p.pos]
        if c == 92 {
            p.pos = p.pos + 2
        } else if c == 34 {
            result = p.source.substr(start, p.pos - start)
            p.pos = p.pos + 1
            return json_string(result)
        } else {
            p.pos = p.pos + 1
        }
    }
    
    return json_string("")
}

JsonValue json_parser_parse_number(JsonParser p) {
    start = p.pos
    
    if p.pos < p.source.len() and p.source[p.pos] == 45 {
        p.pos = p.pos + 1
    }
    
    while p.pos < p.source.len() and p.source[p.pos] >= 48 and p.source[p.pos] <= 57 {
        p.pos = p.pos + 1
    }
    
    is_float = false
    
    if p.pos < p.source.len() and p.source[p.pos] == 46 {
        is_float = true
        p.pos = p.pos + 1
        while p.pos < p.source.len() and p.source[p.pos] >= 48 and p.source[p.pos] <= 57 {
            p.pos = p.pos + 1
        }
    }
    
    if p.pos < p.source.len() {
        e = p.source[p.pos]
        if e == 101 or e == 69 {
            is_float = true
            p.pos = p.pos + 1
            if p.pos < p.source.len() {
                sign = p.source[p.pos]
                if sign == 43 or sign == 45 {
                    p.pos = p.pos + 1
                }
            }
            while p.pos < p.source.len() and p.source[p.pos] >= 48 and p.source[p.pos] <= 57 {
                p.pos = p.pos + 1
            }
        }
    }
    
    num_str = p.source.substr(start, p.pos - start)
    
    if is_float {
        return json_number(parse_float(num_str))
    } else {
        return json_int(parse_int(num_str))
    }
}

JsonValue json_parser_parse_array(JsonParser p) {
    p.pos = p.pos + 1
    items = []
    
    json_parser_skip_ws(p)
    
    if p.pos < p.source.len() and p.source[p.pos] == 93 {
        p.pos = p.pos + 1
        return json_array(items)
    }
    
    while true {
        json_parser_skip_ws(p)
        item = json_parser_parse(p)
        items.push(item)
        
        json_parser_skip_ws(p)
        
        if p.pos < p.source.len() and p.source[p.pos] == 93 {
            p.pos = p.pos + 1
            break
        }
        
        if p.pos < p.source.len() and p.source[p.pos] == 44 {
            p.pos = p.pos + 1
        } else {
            break
        }
    }
    
    return json_array(items)
}

JsonValue json_parser_parse_object(JsonParser p) {
    p.pos = p.pos + 1
    keys = []
    values = []
    
    json_parser_skip_ws(p)
    
    if p.pos < p.source.len() and p.source[p.pos] == 125 {
        p.pos = p.pos + 1
        return json_object(keys, values)
    }
    
    while true {
        json_parser_skip_ws(p)
        
        if p.pos < p.source.len() and p.source[p.pos] == 34 {
            key_val = json_parser_parse_string(p)
            key = key_val.string_val
        } else {
            break
        }
        
        json_parser_skip_ws(p)
        
        if p.pos < p.source.len() and p.source[p.pos] == 58 {
            p.pos = p.pos + 1
        } else {
            break
        }
        
        json_parser_skip_ws(p)
        
        value = json_parser_parse(p)
        
        keys.push(key)
        values.push(value)
        
        json_parser_skip_ws(p)
        
        if p.pos < p.source.len() and p.source[p.pos] == 125 {
            p.pos = p.pos + 1
            break
        }
        
        if p.pos < p.source.len() and p.source[p.pos] == 44 {
            p.pos = p.pos + 1
        } else {
            break
        }
    }
    
    return json_object(keys, values)
}

// JSON Emitter
instance JsonEmitter {
    str output
}

JsonEmitter json_emitter_new() {
    e = JsonEmitter.new()
    e.output = ""
    return e
}

str json_emitter_emit(JsonEmitter e, JsonValue value) {
    e.output = ""
    json_emitter_write_value(e, value)
    return e.output
}

void json_emitter_write_value(JsonEmitter e, JsonValue value) {
    if value.type == "null" {
        e.output = e.output + "null"
    } else if value.type == "bool" {
        if value.bool_val {
            e.output = e.output + "true"
        } else {
            e.output = e.output + "false"
        }
    } else if value.type == "number" {
        e.output = e.output + format_float(value.number_val, 10)
    } else if value.type == "string" {
        e.output = e.output + json_emitter_wrap_string(value.string_val)
    } else if value.type == "array" {
        e.output = e.output + "["
        for i in 0..value.array_val.len() {
            if i > 0 {
                e.output = e.output + ","
            }
            json_emitter_write_value(e, value.array_val[i])
        }
        e.output = e.output + "]"
    } else if value.type == "object" {
        e.output = e.output + "{"
        for i in 0..value.object_keys.len() {
            if i > 0 {
                e.output = e.output + ","
            }
            e.output = e.output + json_emitter_wrap_string(value.object_keys[i]) + ":"
            json_emitter_write_value(e, value.object_values[i])
        }
        e.output = e.output + "}"
    }
}

// Wrap string in quotes with escaping
str json_emitter_wrap_string(str s) {
    result = "\""
    bs = "\\"
    dq = "\""
    nl = "\n"
    cr = "\r"
    tab = "\t"
    
    for i in 0..s.len() {
        c = s[i]
        if c == dq {
            result = result + bs + dq
        } else if c == bs {
            result = result + bs + bs
        } else if c == nl {
            result = result + bs + "n"
        } else if c == cr {
            result = result + bs + "r"
        } else if c == tab {
            result = result + bs + "t"
        } else {
            result = result + c
        }
    }
    result = result + "\""
    return result
}

// High-level API
JsonValue parse(str json_str) {
    parser = json_parser_new(json_str)
    return json_parser_parse(parser)
}

str emit(JsonValue value) {
    emitter = json_emitter_new()
    return json_emitter_emit(emitter, value)
}

// Convenience functions
JsonValue obj(str k1, JsonValue v1) {
    keys = [k1]
    values = [v1]
    return json_object(keys, values)
}

JsonValue obj2(str k1, JsonValue v1, str k2, JsonValue v2) {
    keys = [k1, k2]
    values = [v1, v2]
    return json_object(keys, values)
}

JsonValue obj3(str k1, JsonValue v1, str k2, JsonValue v2, str k3, JsonValue v3) {
    keys = [k1, k2, k3]
    values = [v1, v2, v3]
    return json_object(keys, values)
}

JsonValue arr(JsonValue v1) {
    return json_array([v1])
}

JsonValue arr2(JsonValue v1, JsonValue v2) {
    return json_array([v1, v2])
}

JsonValue arr3(JsonValue v1, JsonValue v2, JsonValue v3) {
    return json_array([v1, v2, v3])
}

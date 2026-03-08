module main

// Level 7: Error handling patterns
// Tests: optional return values, null checks (simulated with sentinel values)

// Simulated optional: return -1 for error
int parse(str s) {
    if s == "" { return -1 }
    return 42
}

int main() {
    print("=== Level 7: Error Handling ===")
    
    result = parse("hello")
    if result == -1 {
        print("parse failed")
    } else {
        print("parse succeeded:")
        print(result)
    }
    
    result2 = parse("")
    if result2 == -1 {
        print("parse failed (empty string)")
    } else {
        print("parse succeeded:")
        print(result2)
    }
    
    return 0
}

module main

// ============================================================================
// String Functions Demo
// Shows string module functional API
// ============================================================================

import string

// ----------------------------------------------------------------------------
// Main
// ----------------------------------------------------------------------------
int main() {
    print("=== String Functions Demo ===")
    print("")
    
    test = "hello"
    world = "world"
    
    print("--- Basic Functions ---")
    
    // Get length
    test_len = string.len(test)
    print("string.len(\"hello\") = " + string.format_int(test_len))
    
    // Substring
    sub = string.substr(test, 0, 3)
    print("string.substr(\"hello\", 0, 3) = " + sub)
    
    // Contains
    has_ell = string.contains(test, "ell")
    print("string.contains(\"hello\", \"ell\") = " + string.format_int(has_ell))
    
    print("")
    print("--- Transform Functions ---")
    
    // Repeat
    repeated = string.repeat(test, 3)
    print("string.repeat(\"hello\", 3) = " + repeated)
    
    // Pad
    padded = string.pad_left(test, 10, " ")
    print("string.pad_left(\"hello\", 10, \" \") = \"" + padded + "\"")
    
    print("")
    print("--- Parse Functions ---")
    
    // Parse int
    num = string.parse_int("42")
    print("string.parse_int(\"42\") = " + string.format_int(num))
    
    // Parse float
    fval = string.parse_float("3.14")
    print("string.parse_float(\"3.14\") = " + string.format_float(fval, 2))
    
    print("")
    print("--- Check Functions ---")
    
    // Starts with
    starts = string.starts_with("hello", "he")
    print("string.starts_with(\"hello\", \"he\") = " + string.format_int(starts))
    
    // Ends with
    ends = string.ends_with("hello", "lo")
    print("string.ends_with(\"hello\", \"lo\") = " + string.format_int(ends))
    
    print("")
    print("--- Concatenation ---")
    
    greeting = "hello" + " " + "world"
    print("\"hello\" + \" \" + \"world\" = " + greeting)
    
    print("")
    print("=== Demo Complete ===")
    
    return 0
}

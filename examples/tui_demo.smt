module main

import string

// Simple TUI demo - test string utilities

int main() {
    print("=== String Utilities Demo ===")
    print("")
    
    // Test format_int
    print("format_int(42) = [" + string.format_int(42) + "]")
    print("format_int(-100) = [" + string.format_int(-100) + "]")
    print("")
    
    // Test format_float
    print("format_float(3.14, 2) = [" + string.format_float(3.14, 2) + "]")
    print("")
    
    // Test repeat
    print("repeat('-', 10) = [" + string.repeat("-", 10) + "]")
    print("")
    
    // Test pad_left
    print("pad_left('42', 5, '0') = [" + string.pad_left("42", 5, "0") + "]")
    print("")
    
    // Test pad_right
    print("pad_right('Hi', 5, '.') = [" + string.pad_right("Hi", 5, ".") + "]")
    print("")
    
    // Test substr
    s = "Hello, World!"
    print("s = [" + s + "]")
    print("substr(s, 0, 5) = [" + string.substr(s, 0, 5) + "]")
    print("")
    
    // Test center
    print("center('X', 7, '-') = [" + string.center("X", 7, "-") + "]")
    print("")
    
    // Test len
    print("len(s) = " + string.format_int(string.len(s)))
    print("")
    
    // Test parse_int
    print("parse_int('42') = " + string.format_int(string.parse_int("42")))
    print("")
    
    // Draw a simple box using string utilities
    print("=== Simple Box ===")
    print("+" + string.repeat("-", 20) + "+")
    print("|" + string.pad_right("Hello", 20, " ") + "|")
    print("|" + string.pad_right("World", 20, " ") + "|")
    print("+" + string.repeat("-", 20) + "+")
    print("")
    
    // Progress bar simulation
    print("=== Progress Bar ===")
    filled = string.repeat("#", 15)
    empty = string.repeat("-", 5)
    print("[" + filled + empty + "] 75%")
    print("")
    
    print("=== Demo Complete ===")
    
    return 0
}

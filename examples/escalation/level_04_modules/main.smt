module main

// Level 4: Modules - imports, module resolution
// Tests: import statement, module path resolution, cross-module types

import math.vec2

int main() {
    print("=== Level 4: Modules ===")
    
    // Use imported type
    v = Vec2.new(1.0, 2.0)
    print("v.length() =")
    print(v.length())
    
    // Use another imported instance
    v2 = Vec2.new(3.0, 4.0)
    print("v2.length() =")
    print(v2.length())
    
    return 0
}

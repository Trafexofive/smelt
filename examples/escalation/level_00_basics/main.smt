module main

// Level 0: Basics - literals, arithmetic, type inference
// Tests: int, f32, f64, bool, str types + arithmetic + print formatting
// Updated with builtin functions: len(), str(), contains(), substr(), eq()

int main() {
    // Integer arithmetic with type inference
    a = 10
    b = 20
    c = a + b * 2
    d = (c - a) / 2
    e = d % 7

    // Float arithmetic (f32) - explicit types for expressions
    f32 x = 3.14
    f32 y = x * 2.0
    f32 z = y / 1.5

    // Float arithmetic (f64)
    f64 pi = 3.14159265359
    f64 radius = 5.0
    f64 circumference = 2.0 * pi * radius
    f64 area = pi * radius * radius

    // Boolean logic with type inference
    bool flag = true
    is_positive = a > 0
    is_even = (e % 2) == 0

    // String operations with builtins
    greeting = "hello"
    world = "world"
    full = greeting + " " + world + "!"
    
    // Test len() builtin
    len_greeting = len(greeting)
    len_full = len(full)
    
    // Test contains() builtin
    has_hello = contains(full, "hello")
    has_foo = contains(full, "foo")
    
    // Test substr() builtin
    sub = substr(full, 0, 5)
    
    // Test eq() builtin for strings
    same = eq(greeting, "hello")
    diff = eq(greeting, "goodbye")
    
    print("=== Level 0: Basics ===")
    print(a)
    print(b)
    print(c)
    print(d)
    print(e)
    print(x)
    print(y)
    print(z)
    print(pi)
    print(radius)
    print(circumference)
    print(area)
    print(flag)
    print(is_positive)
    print(is_even)
    print(greeting)
    print(full)
    print("len(greeting) = {len_greeting}")
    print("len(full) = {len_full}")
    print("has_hello = {has_hello}")
    print("has_foo = {has_foo}")
    print("sub = {sub}")
    print("same = {same}")
    print("diff = {diff}")
    print("str(c) = {str(c)}")

    return 0
}

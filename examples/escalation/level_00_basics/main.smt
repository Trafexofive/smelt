module main

// Level 0: Basics - literals, arithmetic, type inference
// Tests: int, f32, f64, bool, str types + arithmetic + print formatting

int main() {
    // Integer arithmetic with type inference
    int a = 10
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

    // String concatenation
    str greeting = "hello"
    full = greeting + " world!"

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
    print(full)

    return 0
}

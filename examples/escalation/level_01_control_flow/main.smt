module main

// Level 1: Control Flow - for, while, if/else, nested conditions
// Tests: C-style for loops, while loops, if/else chains, compound conditions
// Updated with builtin functions

int factorial(int n) {
    result = 1
    for i = 1; i <= n; i++ {
        result = result * i
    }
    return result
}

bool is_prime(int n) {
    if n < 2 { return false }
    if n == 2 { return true }
    if n % 2 == 0 { return false }

    i = 3
    while i * i <= n {
        if n % i == 0 { return false }
        i = i + 2
    }
    return true
}

int main() {
    print("=== Level 1: Control Flow ===")

    // For loop with accumulator
    total = 0
    for i = 0; i <= 100; i++ {
        total = total + i
    }
    print("sum 0..100 = {total}")

    // Nested for loops (multiplication table snippet)
    print("multiplication table (3x3):")
    for i = 1; i <= 3; i++ {
        row = ""
        for j = 1; j <= 3; j++ {
            product = i * j
            row = row + str(product)
            if j < 3 {
                row = row + " "
            }
        }
        print(row)
    }

    // While loop with decrement
    countdown = 5
    while countdown > 0 {
        print("countdown: {countdown}")
        countdown = countdown - 1
    }
    print("liftoff!")

    // If/else chain with string operations
    test_str = "smelt"
    
    if contains(test_str, "sm") {
        print("contains 'sm': true")
    }
    
    if eq(substr(test_str, 0, 3), "sme") {
        print("substr matches: true")
    }
    
    // Test len() in condition
    if len(test_str) == 5 {
        print("len is 5: true")
    }

    // Compound conditions
    a = 10
    b = 20
    c = 30
    
    if a < b and b < c {
        print("a < b < c: true")
    }
    
    if a > b or b > c {
        print("this won't print")
    } else {
        print("else branch works")
    }

    // Factorial test
    fact_5 = factorial(5)
    print("factorial(5) = {fact_5}")

    // Prime test
    is_17_prime = is_prime(17)
    print("is_prime(17) = {is_17_prime}")
    
    is_18_prime = is_prime(18)
    print("is_prime(18) = {is_18_prime}")

    return 0
}

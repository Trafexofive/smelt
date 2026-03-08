module main

// Level 1: Control Flow - for, while, if/else, nested conditions
// Tests: C-style for loops, while loops, if/else chains, compound conditions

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
    print("sum 0..100 =")
    print(total)
    
    // Nested for loops (multiplication table snippet)
    print("multiplication table (3x3):")
    for i = 1; i <= 3; i++ {
        row = ""
        for j = 1; j <= 3; j++ {
            product = i * j
            print(product)
        }
    }
    
    // While loop with decrement
    countdown = 5
    while countdown > 0 {
        countdown--
    }
    print("countdown done")
    
    // If/else chain
    score = 85
    if score >= 90 {
        print("grade: A")
    } else if score >= 80 {
        print("grade: B")
    } else if score >= 70 {
        print("grade: C")
    } else if score >= 60 {
        print("grade: D")
    } else {
        print("grade: F")
    }
    
    // Compound conditions
    x = 15
    if x > 10 and x < 20 {
        print("x is between 10 and 20")
    }
    
    if x == 5 or x == 15 or x == 25 {
        print("x is a special value")
    }
    
    // Function calls with control flow
    print("factorial(5) =")
    print(factorial(5))
    
    print("primes up to 20:")
    for n = 1; n <= 20; n++ {
        if is_prime(n) {
            print(n)
        }
    }
    
    return 0
}

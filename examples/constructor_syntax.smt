module main

import string

instance Person {
    str name
    int age
    str email
}

int main() {
    print("=== Constructor Syntax Demo ===")
    print("")
    
    // Implicit type declaration
    p1 = Person("Alice", 30, "alice@example.com")
    print("p1: {p1.name}, age {p1.age}")
    
    return 0
}

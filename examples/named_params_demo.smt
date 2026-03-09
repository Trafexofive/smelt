module main

import string

instance Person {
    str name
    int age
    str email
}

int main() {
    print("=== Named Parameter Constructor Demo ===")
    
    // Positional (still works)
    p1 = Person("Alice", 30, "alice@example.com")
    print("p1: {p1.name}, age {p1.age}")
    
    // Named parameters (new feature)
    p2 = Person(name: "Bob", age: 25, email: "bob@example.com")
    print("p2: {p2.name}, age {p2.age}")
    
    // Named parameters in any order
    p3 = Person(email: "carol@example.com", name: "Carol", age: 35)
    print("p3: {p3.name}, age {p3.age}")
    
    // Partial named parameters (remaining use defaults/null)
    p4 = Person(name: "Dave")
    print("p4: {p4.name}")
    
    return 0
}

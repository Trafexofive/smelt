module main

import string

instance Person {
    str name
    int age
}

int main() {
    print("=== Constructor Syntax Demo ===")
    print("")
    
    // Explicit type annotations
    Person person = Person("Alice", 30)
    print("Created: {person.name}, age {person.age}")
    
    Person p1 = Person("Bob", 25)
    Person p2 = Person("Carol", 35)
    
    print("p1: {p1.name}, age {p1.age}")
    print("p2: {p2.name}, age {p2.age}")
    
    return 0
}

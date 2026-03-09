module main

import string

instance Person {
    str name
    int age
}

int main() {
    print("=== Advanced Interpolation Demo ===")
    print("")
    
    // Simple variable interpolation
    count = 5
    print("Count: {count}")
    
    // Multiple interpolations
    x = 10
    y = 20
    sum = x + y
    print("x={x}, y={y}, sum={sum}")
    
    // Instance member interpolation
    person = Person.new()
    person.name = "Alice"
    person.age = 30
    
    print("Name: {person.name}, Age: {person.age}")
    
    // String interpolation
    msg = "world"
    print("Hello {msg}!")
    
    // Expression interpolation
    double_count = count * 2
    print("Double count: {double_count}")
    
    return 0
}

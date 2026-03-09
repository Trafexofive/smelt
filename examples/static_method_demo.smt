module main

import string

instance Counter {
    int value
    
    // Instance method - has self parameter
    void increment(Counter self) {
        self.value = self.value + 1
    }
    
    // Static method - no self parameter
    int add(int a, int b) {
        return a + b
    }
}

int main() {
    print("=== Static Method Demo ===")
    
    str test = "Hello, World!"
    int length = string.len(test)
    // Static method call with interpolation
    print("Counter.add(10, 20) = {Counter.add(10, 20) + length}, length is {length}")
    
    // Instance method call
    Counter c = Counter(0)
    c.increment()
    print("Counter value after increment: {c.value}")
    
    return 0
}

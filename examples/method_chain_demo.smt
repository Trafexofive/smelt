module main

import string

instance Counter {
    int value
    
    Counter increment(Counter self) {
        self.value = self.value + 1
        return self
    }
    
    Counter double(Counter self) {
        self.value = self.value * 2
        return self
    }
}

int main() {
    print("=== Method Chaining Demo ===")
    
    // Method chaining with explicit temp variables (MVP approach)
    Counter c = Counter(0)
    c = c.increment()
    c = c.increment()
    c = c.double()
    c = c.increment()
    
    print("Result: " + string.format_int(c.value))
    print("Method chaining works with explicit assignment!")
    
    return 0
}

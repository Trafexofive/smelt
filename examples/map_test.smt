module main

int main() {
    print("=== Map Test ===")
    
    // Create map
    m = {a: 1, b: 2, c: 3}
    
    print("m[a]: {m[a]}")
    print("m[b]: {m[b]}")
    print("m[c]: {m[c]}")
    
    // Update
    m[a] = 100
    print("After update m[a]: {m[a]}")
    
    // Map with int value
    store = {count: 42}
    print("store[count]: {store[count]}")
    
    return 0
}

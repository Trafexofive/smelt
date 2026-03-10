module main

import string

int main() {
    print("=== 2D Arrays Test ===")
    
    // 2D array
    test = [[1, 2], [3, 4]]
    
    print("Before: {test[0][0]}")
    test[0][0] = 42
    print("After: {test[0][0]}")
    
    print("test[0][1]: {test[0][1]}")
    print("test[1][0]: {test[1][0]}")
    print("test[1][1]: {test[1][1]}")
    
    return 0
}

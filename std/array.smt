module array

// ============================================================================
// Array Module - Dynamic arrays with length tracking
// Arrays are GC-managed with automatic resizing
// ============================================================================

extern "smelt_array.h" {
    void* smelt_array_new(int element_size, int initial_capacity)
    int smelt_array_len(void* arr)
    int smelt_array_get(void* arr, int index)
    void smelt_array_set(void* arr, int index, int value)
    void smelt_array_push(void* arr, int value)
    int smelt_array_pop(void* arr)
}

// Create new int array with initial capacity
void* new_int_array(int initial_capacity) {
    return smelt_array_new(4, initial_capacity)  // 4 bytes for int
}

// Get array length
int len(void* arr) {
    return smelt_array_len(arr)
}

// Get element at index (for int arrays)
int get(void* arr, int index) {
    return smelt_array_get(arr, index)
}

// Set element at index (for int arrays)
void set(void* arr, int index, int value) {
    smelt_array_set(arr, index, value)
}

// Push element to int array
void push(void* arr, int value) {
    smelt_array_push(arr, value)
}

// Pop element from int array
int pop(void* arr) {
    return smelt_array_pop(arr)
}

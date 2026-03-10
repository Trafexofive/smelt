#include "runtime/smelt_array.h"
#include "runtime/smelt_gc.h"
#include <stdio.h>
#include <assert.h>

int main() {
    printf("=== Array Runtime Tests ===\n");
    
    smelt_gc_init();
    
    // Test 1: Create array
    printf("Test 1: Create array... ");
    smelt_array_t* arr = smelt_array_new(sizeof(int), 4);
    assert(arr != NULL);
    assert(arr->length == 0);
    assert(arr->capacity == 4);
    assert(arr->element_size == sizeof(int));
    printf("PASS\n");
    
    // Test 2: Push elements
    printf("Test 2: Push elements... ");
    smelt_array_push(arr, 10);
    smelt_array_push(arr, 20);
    smelt_array_push(arr, 30);
    assert(arr->length == 3);
    printf("PASS\n");
    
    // Test 3: Get elements
    printf("Test 3: Get elements... ");
    int v1 = smelt_array_get(arr, 0);
    int v2 = smelt_array_get(arr, 1);
    int v3 = smelt_array_get(arr, 2);
    assert(v1 == 10);
    assert(v2 == 20);
    assert(v3 == 30);
    printf("PASS\n");

    // Test 4: Set elements
    printf("Test 4: Set elements... ");
    smelt_array_set(arr, 1, 100);
    int v = smelt_array_get(arr, 1);
    assert(v == 100);
    printf("PASS\n");
    
    // Test 5: Pop element
    printf("Test 5: Pop element... ");
    int popped = smelt_array_pop(arr);
    assert(popped == 30);
    assert(arr->length == 2);
    printf("PASS\n");
    
    // Test 6: Array length
    printf("Test 6: Array length... ");
    assert(smelt_array_len(arr) == 2);
    printf("PASS\n");
    
    // Test 7: Resize
    printf("Test 7: Resize... ");
    for (int i = 0; i < 10; i++) {
        smelt_array_push(arr, i);
    }
    assert(arr->length == 12);
    assert(arr->capacity >= 12);
    printf("PASS\n");
    
    smelt_gc_free_all();
    
    printf("\nAll array runtime tests passed!\n");
    return 0;
}

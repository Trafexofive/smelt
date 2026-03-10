#ifndef SMELT_MAP_H
#define SMELT_MAP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

// ============================================================================
// Map Entry - Key-value pair
// ============================================================================
typedef struct smelt_map_entry {
    char* key;              // String key (GC-managed)
    void* value;            // Value pointer
    int value_type;         // 0=int, 1=pointer
    struct smelt_map_entry* next;
} smelt_map_entry_t;

// ============================================================================
// Map - Hash map structure
// ============================================================================
typedef struct smelt_map {
    smelt_map_entry_t** buckets;
    int bucket_count;
    int size;
} smelt_map_t;

// ============================================================================
// Map Functions
// ============================================================================

// Create new map
smelt_map_t* smelt_map_new(int bucket_count);

// Free map
void smelt_map_free(smelt_map_t* map);

// Get value by key (returns NULL if not found)
void* smelt_map_get(smelt_map_t* map, const char* key);

// Set value by key
void smelt_map_set(smelt_map_t* map, const char* key, void* value);

// Set int value by key
void smelt_map_set_int(smelt_map_t* map, const char* key, int value);

// Get int value by key (returns 0 if not found)
int smelt_map_get_int(smelt_map_t* map, const char* key);

// Check if key exists
int smelt_map_has(smelt_map_t* map, const char* key);

// Get map size
int smelt_map_size(smelt_map_t* map);

// Delete key
void smelt_map_delete(smelt_map_t* map, const char* key);

// Clear all entries
void smelt_map_clear(smelt_map_t* map);

#ifdef __cplusplus
}
#endif

#endif // SMELT_MAP_H

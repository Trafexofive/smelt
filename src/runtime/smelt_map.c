#define _POSIX_C_SOURCE 200809L

#include "smelt_map.h"
#include "smelt_gc.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

// Simple hash function
static unsigned int hash_string(const char* str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

// ============================================================================
// Map Functions
// ============================================================================

smelt_map_t* smelt_map_new(int bucket_count) {
    if (bucket_count <= 0) bucket_count = 16;
    
    smelt_map_t* map = (smelt_map_t*)smelt_gc_alloc(sizeof(smelt_map_t));
    if (!map) return NULL;
    
    map->buckets = (smelt_map_entry_t**)smelt_gc_alloc(sizeof(smelt_map_entry_t*) * bucket_count);
    if (!map->buckets) return NULL;
    
    memset(map->buckets, 0, sizeof(smelt_map_entry_t*) * bucket_count);
    map->bucket_count = bucket_count;
    map->size = 0;
    
    return map;
}

void smelt_map_free(smelt_map_t* map) {
    // GC handles memory, nothing to do here
    (void)map;
}

void* smelt_map_get(smelt_map_t* map, const char* key) {
    if (!map || !key) return NULL;
    
    unsigned int hash = hash_string(key) % map->bucket_count;
    smelt_map_entry_t* entry = map->buckets[hash];
    
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            return entry->value;
        }
        entry = entry->next;
    }
    
    return NULL;
}

void smelt_map_set(smelt_map_t* map, const char* key, void* value) {
    if (!map || !key) return;
    
    unsigned int hash = hash_string(key) % map->bucket_count;
    smelt_map_entry_t* entry = map->buckets[hash];
    
    // Check if key exists
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            entry->value = value;
            entry->value_type = 1;  // pointer
            return;
        }
        entry = entry->next;
    }
    
    // Create new entry
    smelt_map_entry_t* new_entry = (smelt_map_entry_t*)smelt_gc_alloc(sizeof(smelt_map_entry_t));
    new_entry->key = (char*)smelt_gc_alloc(strlen(key) + 1);
    strcpy(new_entry->key, key);
    new_entry->value = value;
    new_entry->value_type = 1;  // pointer
    new_entry->next = map->buckets[hash];
    map->buckets[hash] = new_entry;
    map->size++;
}

void smelt_map_set_int(smelt_map_t* map, const char* key, int value) {
    if (!map || !key) return;
    
    unsigned int hash = hash_string(key) % map->bucket_count;
    smelt_map_entry_t* entry = map->buckets[hash];
    
    // Check if key exists
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            entry->value = (void*)(intptr_t)value;
            entry->value_type = 0;  // int
            return;
        }
        entry = entry->next;
    }
    
    // Create new entry
    smelt_map_entry_t* new_entry = (smelt_map_entry_t*)smelt_gc_alloc(sizeof(smelt_map_entry_t));
    new_entry->key = (char*)smelt_gc_alloc(strlen(key) + 1);
    strcpy(new_entry->key, key);
    new_entry->value = (void*)(intptr_t)value;
    new_entry->value_type = 0;  // int
    new_entry->next = map->buckets[hash];
    map->buckets[hash] = new_entry;
    map->size++;
}

int smelt_map_get_int(smelt_map_t* map, const char* key) {
    void* value = smelt_map_get(map, key);
    if (!value) return 0;
    return (int)(intptr_t)value;
}

int smelt_map_has(smelt_map_t* map, const char* key) {
    return smelt_map_get(map, key) != NULL;
}

int smelt_map_size(smelt_map_t* map) {
    return map ? map->size : 0;
}

void smelt_map_delete(smelt_map_t* map, const char* key) {
    if (!map || !key) return;
    
    unsigned int hash = hash_string(key) % map->bucket_count;
    smelt_map_entry_t* entry = map->buckets[hash];
    smelt_map_entry_t* prev = NULL;
    
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            if (prev) {
                prev->next = entry->next;
            } else {
                map->buckets[hash] = entry->next;
            }
            map->size--;
            return;
        }
        prev = entry;
        entry = entry->next;
    }
}

void smelt_map_clear(smelt_map_t* map) {
    if (!map) return;
    
    for (int i = 0; i < map->bucket_count; i++) {
        map->buckets[i] = NULL;
    }
    map->size = 0;
}

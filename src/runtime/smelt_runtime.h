#ifndef SMELT_RUNTIME_H
#define SMELT_RUNTIME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "smelt_gc.h"
#include "smelt_str.h"
#include "smelt_map.h"
#include "smelt_term.h"
#include "smelt_os.h"

// ============================================================================
// Smelt Runtime Macros - Reduce generated code size
// ============================================================================

// GC allocation shortcuts
#define GC_NEW(T) ((T*)smelt_gc_alloc(sizeof(T)))
#define GC_ARRAY(T, N) ((T*)smelt_gc_alloc(sizeof(T) * (N)))

// Map shortcuts
#define MAP_NEW() smelt_map_new(16)
#define MAP_GET(m, k) smelt_map_get((m), (k))
#define MAP_GET_INT(m, k) smelt_map_get_int((m), (k))
#define MAP_SET(m, k, v) smelt_map_set_int((m), (k), (v))
#define MAP_SET_PTR(m, k, v) smelt_map_set((m), (k), (v))

// String shortcuts
#define STR_CAT(a, b) smelt_str_concat_raw((a), (b))
#define STR_EQ(a, b) smelt_str_eq_raw((a), (b))
#define STR_LEN(s) smelt_str_len((s))
#define STR_FMT_INT(v) smelt_str_format_int((v))
#define STR_FMT_FLT(v, p) smelt_str_format_float((v), (p))

// Array shortcuts
#define ARR_NEW(T, N) ({ T* __a = GC_ARRAY(T, N); __a; })
#define ARR_GET(a, i) ((a)[(i)])
#define ARR_SET(a, i, v) ((a)[(i)] = (v))

// Instance shortcuts
#define INST_NEW(T) GC_NEW(T)
#define INST_GET(i, f) ((i)->f)
#define INST_SET(i, f, v) ((i)->f = (v))

// TUI shortcuts
#define UI_CLR() term_clear()
#define UI_FLUSH() term_flush()
#define UI_GOTO(x, y) term_cursor_goto((x), (y))
#define UI_PUTS(s) term_puts((s))
#define UI_PUTC(c) term_putc((c))

// Print shortcuts
#define PRINT_INT(v) printf("%d\n", (v))
#define PRINT_FLT(v) printf("%f\n", (v))
#define PRINT_STR(s) printf("%s\n", (s))
#define PRINT(fmt, ...) printf((fmt), ##__VA_ARGS__)

// Control flow
#define LOOP_FOREVER for(;;)
#define BREAK break
#define CONTINUE continue
#define RETURN(v) return (v)

// Math shortcuts
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define ABS(v) (((v) < 0) ? -(v) : (v))
#define CLAMP(v, lo, hi) MIN(MAX((v), (lo)), (hi))

// Type helpers
#define CAST(T, v) ((T)(v))
#define PTR(T) T*
#define REF(v) (&(v))
#define DEREF(p) (*(p))

// Scope helpers
#define SCOPE_START {
#define SCOPE_END }
#define UNUSED(v) (void)(v)

// Debug helpers
#define ASSERT(c) do { if (!(c)) { fprintf(stderr, "Assertion failed: %s\n", #c); abort(); } } while(0)
#define TRACE(msg) fprintf(stderr, "[TRACE] %s:%d: %s\n", __FILE__, __LINE__, (msg))

#endif // SMELT_RUNTIME_H

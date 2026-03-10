#ifndef SMELT_RUNTIME_H
#define SMELT_RUNTIME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <pthread.h>

// ============================================================================
// GC - Garbage Collection
// ============================================================================
void smelt_gc_init(void);
void* smelt_gc_alloc(size_t size);
void smelt_gc_scope_enter(void);
void smelt_gc_scope_exit(void);
void smelt_gc_register_var(void** var_ptr);
void smelt_gc_mark(void* ptr);
void smelt_gc_collect(void);
void smelt_gc_free_all(void);
int smelt_gc_get_alloc_count(void);
int smelt_gc_get_collect_count(void);
void smelt_gc_stats(void);

// ============================================================================
// Strings
// ============================================================================
typedef struct { char* data; int len; } smelt_str;
smelt_str smelt_str_from_cstr(const char* s);
smelt_str smelt_str_copy_n(const char* s, size_t n);
void smelt_str_free(smelt_str* s);
int smelt_str_contains_cstr(const smelt_str* s, const char* needle);
smelt_str smelt_str_upper(const smelt_str* s);
smelt_str smelt_str_lower(const smelt_str* s);
int smelt_str_len_cstr(const char* s);
char smelt_str_char_at_cstr(const char* s, int idx);
smelt_str smelt_str_substr_cstr(const char* s, int start, int len);
int smelt_str_contains_cstr_raw(const char* haystack, const char* needle);
char* smelt_str_upper_cstr(const char* s);
char* smelt_str_lower_cstr(const char* s);
char* smelt_str_concat_raw(const char* a, const char* b);
int smelt_str_eq_raw(const char* a, const char* b);
char* smelt_str_format_int(int val);
char* smelt_str_format_float(double val, int precision);
char* smelt_str_repeat(const char* s, int count);
char* smelt_str_pad_left(const char* s, int width, const char* pad_char);
char* smelt_str_pad_right(const char* s, int width, const char* pad_char);
char* smelt_str_trim(const char* s);
char* smelt_str_substr(const char* s, int start, int len);
int smelt_str_parse_int(const char* s);
double smelt_str_parse_float(const char* s);
char* smelt_str_itoa(int val, char* buf, int buf_size);
int smelt_str_len(const char* s);
int smelt_str_char_at(const char* s, int idx);
char* smelt_str_join(const char** parts, int count, const char* sep);

// ============================================================================
// Maps
// ============================================================================
typedef struct smelt_map_entry {
    char* key;
    void* value;
    int value_type;  // 0=int, 1=pointer
    struct smelt_map_entry* next;
} smelt_map_entry_t;

typedef struct smelt_map {
    smelt_map_entry_t** buckets;
    int bucket_count;
    int size;
} smelt_map_t;

smelt_map_t* smelt_map_new(int bucket_count);
void smelt_map_free(smelt_map_t* map);
void* smelt_map_get(smelt_map_t* map, const char* key);
int smelt_map_get_int(smelt_map_t* map, const char* key);
void smelt_map_set(smelt_map_t* map, const char* key, void* value);
void smelt_map_set_int(smelt_map_t* map, const char* key, int value);
int smelt_map_has(smelt_map_t* map, const char* key);
int smelt_map_size(smelt_map_t* map);
void smelt_map_delete(smelt_map_t* map, const char* key);
void smelt_map_clear(smelt_map_t* map);

// ============================================================================
// Terminal / TUI
// ============================================================================
void term_enter_raw(void);
void term_exit_raw(void);
void term_cursor_home(void);
void term_cursor_goto(int x, int y);
void term_cursor_up(int n);
void term_cursor_down(int n);
void term_cursor_left(int n);
void term_cursor_right(int n);
void term_cursor_hide(void);
void term_cursor_show(void);
void term_clear(void);
void term_clear_line(void);
void term_clear_eol(void);
void term_fg(int color);
void term_bg(int color);
void term_reset(void);
void term_bold(int on);
void term_reverse(int on);
void term_box_tl(void);
void term_box_tr(void);
void term_box_bl(void);
void term_box_br(void);
void term_box_h(void);
void term_box_v(void);
void term_putc(char c);
void term_puts(const char* s);
void term_flush(void);
int term_read_key(void);
void term_beep(void);
void term_sleep(int ms);
void term_get_size(int* w, int* h);

// ============================================================================
// OS
// ============================================================================
typedef void (*smelt_signal_handler_t)(int);
smelt_signal_handler_t smelt_signal(int signum, smelt_signal_handler_t handler);
const char* smelt_signal_name(int signum);
void smelt_raise_signal(int signum);
void smelt_block_signal(int signum);
void smelt_unblock_signal(int signum);
int smelt_signal_pending(int signum);
int smelt_getpid(void);
int smelt_getppid(void);
void smelt_exit(int code);
void smelt_abort(void);
const char* smelt_getenv(const char* name);
int smelt_setenv(const char* name, const char* value, int overwrite);
int smelt_unsetenv(const char* name);
long long smelt_time_ms(void);
long long smelt_time_s(void);
void smelt_sleep_ms(int ms);
void smelt_sleep_us(int us);
int smelt_file_exists(const char* path);
int smelt_is_directory(const char* path);
const char* smelt_getcwd(void);
int smelt_chdir(const char* path);
int smelt_mkdir(const char* path);
int smelt_remove(const char* path);

// ============================================================================
// Arrays
// ============================================================================
typedef struct { void* data; int length; int capacity; int element_size; } smelt_array_t;
smelt_array_t* smelt_array_new(int element_size, int initial_capacity);
void smelt_array_free(smelt_array_t* arr);
int smelt_array_len(smelt_array_t* arr);
void* smelt_array_get(smelt_array_t* arr, int index);
void smelt_array_set(smelt_array_t* arr, int index, void* value);
void smelt_array_push(smelt_array_t* arr, void* value);
void* smelt_array_pop(smelt_array_t* arr);
void smelt_array_resize(smelt_array_t* arr, int new_capacity);

// ============================================================================
// Channels
// ============================================================================
typedef struct {
    void** buf;
    int cap;
    int head;
    int tail;
    int count;
    int closed;
    pthread_mutex_t mu;
    pthread_cond_t can_send;
    pthread_cond_t can_recv;
} smelt_channel_t;

smelt_channel_t* smelt_channel_new(int cap);
int smelt_channel_send(smelt_channel_t* ch, void* val);
void* smelt_channel_recv(smelt_channel_t* ch);
int smelt_channel_try_recv(smelt_channel_t* ch, void** out);
void* smelt_channel_try_send(smelt_channel_t* ch, void* val);
void smelt_channel_close(smelt_channel_t* ch);
int smelt_channel_is_closed(smelt_channel_t* ch);

// ============================================================================
// Threads
// ============================================================================
typedef void (*smelt_thread_fn)(void*);

typedef struct {
    smelt_thread_fn fn;
    void* arg;
} smelt_thread_ctx_t;

typedef pthread_t smelt_thread_t;

smelt_thread_t* smelt_thread_spawn(smelt_thread_fn fn, void* arg);
void smelt_thread_join(smelt_thread_t* thread);
void smelt_thread_yield(void);
void smelt_thread_sleep_ms(int ms);

// ============================================================================
// HTTP
// ============================================================================
int smelt_http_listen(int port, int backlog);
int smelt_http_accept(int server_fd);
int smelt_http_read(int client_fd, char* buf, int buf_size);
int smelt_http_write(int client_fd, const char* buf, int len);
void smelt_http_close(int client_fd);

// ============================================================================
// Network
// ============================================================================
int smelt_net_tcp_listen(int port, int backlog);
int smelt_net_tcp_accept(int server_fd);
int smelt_net_tcp_read(int client_fd, char* buf, int buf_size);
int smelt_net_tcp_write(int client_fd, const char* buf, int len);
void smelt_net_tcp_close(int client_fd);

// ============================================================================
// Shell
// ============================================================================
int smelt_shell_exec(const char* cmd);

// ============================================================================
// Math
// ============================================================================
int smelt_math_clamp_i32(int v, int lo, int hi);

// ============================================================================
// Runtime Macros - Reduce generated code size
// ============================================================================
#define GC_NEW(T) ((T*)smelt_gc_alloc(sizeof(T)))
#define GC_ARRAY(T, N) ((T*)smelt_gc_alloc(sizeof(T) * (N)))
#define MAP_NEW() smelt_map_new(16)
#define MAP_GET(m, k) smelt_map_get_int((m), (k))
#define MAP_GET_PTR(m, k) smelt_map_get((m), (k))
#define MAP_SET(m, k, v) smelt_map_set_int((m), (k), (v))
#define MAP_SET_PTR(m, k, v) smelt_map_set((m), (k), (v))
#define STR_CAT(a, b) smelt_str_concat_raw((a), (b))
#define STR_EQ(a, b) smelt_str_eq_raw((a), (b))
#define STR_LEN(s) smelt_str_len((s))
#define STR_FMT_INT(v) smelt_str_format_int((v))
#define STR_FMT_FLT(v, p) smelt_str_format_float((v), (p))
#define ARR_NEW(T, N) ({ T* __a = GC_ARRAY(T, N); __a; })
#define ARR_GET(a, i) ((a)[(i)])
#define ARR_SET(a, i, v) ((a)[(i)] = (v))
#define INST_NEW(T) GC_NEW(T)
#define INST_GET(i, f) ((i)->f)
#define INST_SET(i, f, v) ((i)->f = (v))
#define UI_CLR() term_clear()
#define UI_FLUSH() term_flush()
#define UI_GOTO(x, y) term_cursor_goto((x), (y))
#define UI_PUTS(s) term_puts((s))
#define UI_PUTC(c) term_putc((c))
#define PRINT_INT(v) printf("%d\n", (v))
#define PRINT_FLT(v) printf("%f\n", (v))
#define PRINT_STR(s) printf("%s\n", (s))
#define PRINT(fmt, ...) printf((fmt), ##__VA_ARGS__)
#define LOOP_FOREVER for(;;)
#define BREAK break
#define CONTINUE continue
#define RETURN(v) return (v)
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define ABS(v) (((v) < 0) ? -(v) : (v))
#define CLAMP(v, lo, hi) MIN(MAX((v), (lo)), (hi))
#define CAST(T, v) ((T)(v))
#define PTR(T) T*
#define REF(v) (&(v))
#define DEREF(p) (*(p))
#define SCOPE_START {
#define SCOPE_END }
#define UNUSED(v) (void)(v)
#define ASSERT(c) do { if (!(c)) { fprintf(stderr, "Assertion failed: %s\n", #c); abort(); } } while(0)
#define TRACE(msg) fprintf(stderr, "[TRACE] %s:%d: %s\n", __FILE__, __LINE__, (msg))

#endif // SMELT_RUNTIME_H

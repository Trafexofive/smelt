#ifndef SMELT_RUNTIME_THREAD_H
#define SMELT_RUNTIME_THREAD_H

#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*smelt_thread_fn)(void*);

typedef struct {
    pthread_t handle;
    int active;
} smelt_thread;

typedef struct {
    pthread_mutex_t native;
    int initialized;
} smelt_mutex;

typedef struct {
    smelt_thread* items;
    int len;
    int cap;
} smelt_threadgroup;

/* Backward-compatible detached spawn API. */
int smelt_thread_spawn(smelt_thread_fn fn, void* arg);

/* Joinable thread API. */
int smelt_thread_start(smelt_thread* out, smelt_thread_fn fn, void* arg);
int smelt_thread_join(smelt_thread* t);

/* Thread-group helpers. */
int smelt_threadgroup_init(smelt_threadgroup* tg);
int smelt_threadgroup_spawn(smelt_threadgroup* tg, smelt_thread_fn fn, void* arg);
int smelt_threadgroup_join(smelt_threadgroup* tg);
void smelt_threadgroup_destroy(smelt_threadgroup* tg);

/* Mutex API. */
int smelt_mutex_init(smelt_mutex* mu);
int smelt_mutex_lock(smelt_mutex* mu);
int smelt_mutex_unlock(smelt_mutex* mu);
int smelt_mutex_destroy(smelt_mutex* mu);

#ifdef __cplusplus
}
#endif

#endif

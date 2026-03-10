#include "smelt_runtime.h"
#include <stdlib.h>
#include <time.h>
#include <sched.h>

typedef struct {
    smelt_thread_fn fn;
    void* arg;
} smelt_start_ctx;

static void* smelt_thread_entry(void* ptr) {
    smelt_start_ctx* ctx = (smelt_start_ctx*)ptr;
    smelt_thread_fn fn = ctx->fn;
    void* arg = ctx->arg;
    free(ctx);
    fn(arg);
    return 0;
}

smelt_thread_t* smelt_thread_spawn(smelt_thread_fn fn, void* arg) {
    pthread_t* th = (pthread_t*)malloc(sizeof(pthread_t));
    smelt_start_ctx* ctx;

    if (!fn || !th) {
        if (th) free(th);
        return NULL;
    }

    ctx = (smelt_start_ctx*)malloc(sizeof(smelt_start_ctx));
    if (!ctx) {
        free(th);
        return NULL;
    }

    ctx->fn = fn;
    ctx->arg = arg;

    if (pthread_create(th, NULL, smelt_thread_entry, ctx) != 0) {
        free(ctx);
        free(th);
        return NULL;
    }

    return th;
}

void smelt_thread_join(smelt_thread_t* thread) {
    if (thread) {
        pthread_join(*thread, NULL);
        free(thread);
    }
}

void smelt_thread_yield(void) {
    sched_yield();
}

void smelt_thread_sleep_ms(int ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000;
    nanosleep(&ts, NULL);
}

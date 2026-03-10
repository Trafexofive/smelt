#include "smelt_runtime.h"

#include <stdlib.h>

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

int smelt_thread_spawn(smelt_thread_fn fn, void* arg) {
    pthread_t th;
    smelt_start_ctx* ctx;

    if (!fn) {
        return -1;
    }

    ctx = (smelt_start_ctx*)malloc(sizeof(smelt_start_ctx));
    if (!ctx) {
        return -1;
    }
    ctx->fn = fn;
    ctx->arg = arg;

    if (pthread_create(&th, 0, smelt_thread_entry, ctx) != 0) {
        free(ctx);
        return -1;
    }

    if (pthread_detach(th) != 0) {
        return -1;
    }

    return 0;
}

int smelt_thread_start(smelt_thread* out, smelt_thread_fn fn, void* arg) {
    smelt_start_ctx* ctx;

    if (!out || !fn) {
        return -1;
    }

    ctx = (smelt_start_ctx*)malloc(sizeof(smelt_start_ctx));
    if (!ctx) {
        return -1;
    }
    ctx->fn = fn;
    ctx->arg = arg;

    if (pthread_create(&out->handle, 0, smelt_thread_entry, ctx) != 0) {
        free(ctx);
        return -1;
    }

    out->active = 1;
    return 0;
}

int smelt_thread_join(smelt_thread* t) {
    if (!t || !t->active) {
        return -1;
    }

    if (pthread_join(t->handle, 0) != 0) {
        return -1;
    }

    t->active = 0;
    return 0;
}

int smelt_threadgroup_init(smelt_threadgroup* tg) {
    if (!tg) {
        return -1;
    }
    tg->items = 0;
    tg->len = 0;
    tg->cap = 0;
    return 0;
}

int smelt_threadgroup_spawn(smelt_threadgroup* tg, smelt_thread_fn fn, void* arg) {
    smelt_thread* next;
    int new_cap;

    if (!tg || !fn) {
        return -1;
    }

    if (tg->len == tg->cap) {
        new_cap = (tg->cap == 0) ? 4 : (tg->cap * 2);
        next = (smelt_thread*)realloc(tg->items, (size_t)new_cap * sizeof(smelt_thread));
        if (!next) {
            return -1;
        }
        tg->items = next;
        tg->cap = new_cap;
    }

    if (smelt_thread_start(&tg->items[tg->len], fn, arg) != 0) {
        return -1;
    }

    tg->len += 1;
    return 0;
}

int smelt_threadgroup_join(smelt_threadgroup* tg) {
    int i;

    if (!tg) {
        return -1;
    }

    for (i = 0; i < tg->len; ++i) {
        if (smelt_thread_join(&tg->items[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

void smelt_threadgroup_destroy(smelt_threadgroup* tg) {
    if (!tg) {
        return;
    }

    free(tg->items);
    tg->items = 0;
    tg->len = 0;
    tg->cap = 0;
}

int smelt_mutex_init(smelt_mutex* mu) {
    if (!mu) {
        return -1;
    }
    if (pthread_mutex_init(&mu->native, 0) != 0) {
        return -1;
    }
    mu->initialized = 1;
    return 0;
}

int smelt_mutex_lock(smelt_mutex* mu) {
    if (!mu || !mu->initialized) {
        return -1;
    }
    return pthread_mutex_lock(&mu->native) == 0 ? 0 : -1;
}

int smelt_mutex_unlock(smelt_mutex* mu) {
    if (!mu || !mu->initialized) {
        return -1;
    }
    return pthread_mutex_unlock(&mu->native) == 0 ? 0 : -1;
}

int smelt_mutex_destroy(smelt_mutex* mu) {
    if (!mu || !mu->initialized) {
        return -1;
    }
    if (pthread_mutex_destroy(&mu->native) != 0) {
        return -1;
    }
    mu->initialized = 0;
    return 0;
}

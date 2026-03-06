#include "runtime/smelt_channel.h"
#include "runtime/smelt_thread.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    smelt_mutex* mu;
    int* counter;
    int loops;
} counter_ctx;

typedef struct {
    smelt_channel* ch;
    int count;
} producer_ctx;

typedef struct {
    smelt_channel* ch;
    int got;
    int sum;
} consumer_ctx;

static void counter_worker(void* arg) {
    int i;
    counter_ctx* ctx = (counter_ctx*)arg;

    for (i = 0; i < ctx->loops; ++i) {
        smelt_mutex_lock(ctx->mu);
        *(ctx->counter) += 1;
        smelt_mutex_unlock(ctx->mu);
    }
}

static void producer_worker(void* arg) {
    int i;
    producer_ctx* ctx = (producer_ctx*)arg;

    for (i = 1; i <= ctx->count; ++i) {
        int* val = (int*)malloc(sizeof(int));
        if (!val) {
            continue;
        }
        *val = i;
        if (smelt_channel_send(ctx->ch, val) != 0) {
            free(val);
            break;
        }
    }
    smelt_channel_close(ctx->ch);
}

static void consumer_worker(void* arg) {
    consumer_ctx* ctx = (consumer_ctx*)arg;

    for (;;) {
        int* val = (int*)smelt_channel_recv(ctx->ch);
        if (!val) {
            break;
        }
        ctx->sum += *val;
        ctx->got += 1;
        free(val);
    }
}

int main(void) {
    smelt_threadgroup tg;
    smelt_mutex mu;
    counter_ctx cctx;
    producer_ctx pctx;
    consumer_ctx cns;
    smelt_thread prod;
    smelt_thread cons;
    smelt_channel* ch;
    int counter = 0;
    int threads = 8;
    int loops = 10000;
    int i;
    int expected_sum;

    if (smelt_mutex_init(&mu) != 0) {
        fprintf(stderr, "mutex init failed\n");
        return 1;
    }

    if (smelt_threadgroup_init(&tg) != 0) {
        fprintf(stderr, "threadgroup init failed\n");
        return 1;
    }

    cctx.mu = &mu;
    cctx.counter = &counter;
    cctx.loops = loops;

    for (i = 0; i < threads; ++i) {
        if (smelt_threadgroup_spawn(&tg, counter_worker, &cctx) != 0) {
            fprintf(stderr, "threadgroup spawn failed\n");
            return 1;
        }
    }

    if (smelt_threadgroup_join(&tg) != 0) {
        fprintf(stderr, "threadgroup join failed\n");
        return 1;
    }

    smelt_threadgroup_destroy(&tg);
    smelt_mutex_destroy(&mu);

    if (counter != threads * loops) {
        fprintf(stderr, "counter mismatch: got=%d expected=%d\n", counter, threads * loops);
        return 1;
    }

    ch = smelt_channel_new(32);
    if (!ch) {
        fprintf(stderr, "channel init failed\n");
        return 1;
    }

    pctx.ch = ch;
    pctx.count = 1000;

    cns.ch = ch;
    cns.got = 0;
    cns.sum = 0;

    if (smelt_thread_start(&prod, producer_worker, &pctx) != 0) {
        fprintf(stderr, "producer start failed\n");
        return 1;
    }
    if (smelt_thread_start(&cons, consumer_worker, &cns) != 0) {
        fprintf(stderr, "consumer start failed\n");
        return 1;
    }

    if (smelt_thread_join(&prod) != 0 || smelt_thread_join(&cons) != 0) {
        fprintf(stderr, "join failed\n");
        return 1;
    }

    expected_sum = (pctx.count * (pctx.count + 1)) / 2;
    if (cns.got != pctx.count) {
        fprintf(stderr, "channel count mismatch: got=%d expected=%d\n", cns.got, pctx.count);
        return 1;
    }
    if (cns.sum != expected_sum) {
        fprintf(stderr, "channel sum mismatch: got=%d expected=%d\n", cns.sum, expected_sum);
        return 1;
    }

    smelt_channel_free(ch);

    printf("runtime thread/channel tests passed\n");
    return 0;
}

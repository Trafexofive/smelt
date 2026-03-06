#include "smelt_channel.h"

#include <stdlib.h>

smelt_channel* smelt_channel_new(int cap) {
    smelt_channel* ch;

    if (cap <= 0) {
        return 0;
    }

    ch = (smelt_channel*)malloc(sizeof(smelt_channel));
    if (!ch) {
        return 0;
    }

    ch->buf = (void**)calloc((size_t)cap, sizeof(void*));
    if (!ch->buf) {
        free(ch);
        return 0;
    }

    ch->cap = cap;
    ch->head = 0;
    ch->tail = 0;
    ch->count = 0;
    ch->closed = 0;

    if (pthread_mutex_init(&ch->mu, 0) != 0) {
        free(ch->buf);
        free(ch);
        return 0;
    }
    if (pthread_cond_init(&ch->can_send, 0) != 0) {
        pthread_mutex_destroy(&ch->mu);
        free(ch->buf);
        free(ch);
        return 0;
    }
    if (pthread_cond_init(&ch->can_recv, 0) != 0) {
        pthread_cond_destroy(&ch->can_send);
        pthread_mutex_destroy(&ch->mu);
        free(ch->buf);
        free(ch);
        return 0;
    }

    return ch;
}

int smelt_channel_send(smelt_channel* ch, void* value) {
    if (!ch) {
        return -1;
    }

    pthread_mutex_lock(&ch->mu);

    while (ch->count == ch->cap && !ch->closed) {
        pthread_cond_wait(&ch->can_send, &ch->mu);
    }

    if (ch->closed) {
        pthread_mutex_unlock(&ch->mu);
        return 1;
    }

    ch->buf[ch->tail] = value;
    ch->tail = (ch->tail + 1) % ch->cap;
    ch->count += 1;

    pthread_cond_signal(&ch->can_recv);
    pthread_mutex_unlock(&ch->mu);
    return 0;
}

void* smelt_channel_recv(smelt_channel* ch) {
    void* out;

    if (!ch) {
        return 0;
    }

    pthread_mutex_lock(&ch->mu);

    while (ch->count == 0 && !ch->closed) {
        pthread_cond_wait(&ch->can_recv, &ch->mu);
    }

    if (ch->count == 0 && ch->closed) {
        pthread_mutex_unlock(&ch->mu);
        return 0;
    }

    out = ch->buf[ch->head];
    ch->buf[ch->head] = 0;
    ch->head = (ch->head + 1) % ch->cap;
    ch->count -= 1;

    pthread_cond_signal(&ch->can_send);
    pthread_mutex_unlock(&ch->mu);

    return out;
}

int smelt_channel_try_recv(smelt_channel* ch, void** out) {
    if (!ch || !out) {
        return -1;
    }

    pthread_mutex_lock(&ch->mu);

    if (ch->count == 0) {
        if (ch->closed) {
            pthread_mutex_unlock(&ch->mu);
            return -1;
        }
        pthread_mutex_unlock(&ch->mu);
        return 0;
    }

    *out = ch->buf[ch->head];
    ch->buf[ch->head] = 0;
    ch->head = (ch->head + 1) % ch->cap;
    ch->count -= 1;

    pthread_cond_signal(&ch->can_send);
    pthread_mutex_unlock(&ch->mu);
    return 1;
}

void smelt_channel_close(smelt_channel* ch) {
    if (!ch) {
        return;
    }

    pthread_mutex_lock(&ch->mu);
    ch->closed = 1;
    pthread_cond_broadcast(&ch->can_send);
    pthread_cond_broadcast(&ch->can_recv);
    pthread_mutex_unlock(&ch->mu);
}

void smelt_channel_free(smelt_channel* ch) {
    if (!ch) {
        return;
    }

    pthread_mutex_destroy(&ch->mu);
    pthread_cond_destroy(&ch->can_send);
    pthread_cond_destroy(&ch->can_recv);
    free(ch->buf);
    free(ch);
}

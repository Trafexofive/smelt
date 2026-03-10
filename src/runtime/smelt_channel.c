#include "smelt_runtime.h"
#include <stdlib.h>

smelt_channel_t* smelt_channel_new(int cap) {
    smelt_channel_t* ch;
    if (cap <= 0) cap = 16;
    ch = (smelt_channel_t*)malloc(sizeof(smelt_channel_t));
    if (!ch) return NULL;
    ch->buf = (void**)calloc((size_t)cap, sizeof(void*));
    if (!ch->buf) {
        free(ch);
        return NULL;
    }
    ch->cap = cap;
    ch->head = 0;
    ch->tail = 0;
    ch->count = 0;
    ch->closed = 0;
    if (pthread_mutex_init(&ch->mu, NULL) != 0) {
        free(ch->buf);
        free(ch);
        return NULL;
    }
    if (pthread_cond_init(&ch->can_send, NULL) != 0) {
        pthread_mutex_destroy(&ch->mu);
        free(ch->buf);
        free(ch);
        return NULL;
    }
    if (pthread_cond_init(&ch->can_recv, NULL) != 0) {
        pthread_cond_destroy(&ch->can_send);
        pthread_mutex_destroy(&ch->mu);
        free(ch->buf);
        free(ch);
        return NULL;
    }
    return ch;
}

int smelt_channel_send(smelt_channel_t* ch, void* value) {
    if (!ch) return -1;
    pthread_mutex_lock(&ch->mu);
    while (ch->count >= ch->cap && !ch->closed) {
        pthread_cond_wait(&ch->can_send, &ch->mu);
    }
    if (ch->closed) {
        pthread_mutex_unlock(&ch->mu);
        return -1;
    }
    ch->buf[ch->tail] = value;
    ch->tail = (ch->tail + 1) % ch->cap;
    ch->count++;
    pthread_cond_signal(&ch->can_recv);
    pthread_mutex_unlock(&ch->mu);
    return 0;
}

void* smelt_channel_recv(smelt_channel_t* ch) {
    void* val;
    if (!ch) return NULL;
    pthread_mutex_lock(&ch->mu);
    while (ch->count == 0 && !ch->closed) {
        pthread_cond_wait(&ch->can_recv, &ch->mu);
    }
    if (ch->count == 0) {
        pthread_mutex_unlock(&ch->mu);
        return NULL;
    }
    val = ch->buf[ch->head];
    ch->head = (ch->head + 1) % ch->cap;
    ch->count--;
    pthread_cond_signal(&ch->can_send);
    pthread_mutex_unlock(&ch->mu);
    return val;
}

int smelt_channel_try_recv(smelt_channel_t* ch, void** out) {
    if (!ch || !out) return -1;
    pthread_mutex_lock(&ch->mu);
    if (ch->count == 0) {
        pthread_mutex_unlock(&ch->mu);
        return ch->closed ? -1 : 0;
    }
    *out = ch->buf[ch->head];
    ch->head = (ch->head + 1) % ch->cap;
    ch->count--;
    pthread_cond_signal(&ch->can_send);
    pthread_mutex_unlock(&ch->mu);
    return 1;
}

void smelt_channel_close(smelt_channel_t* ch) {
    if (!ch) return;
    pthread_mutex_lock(&ch->mu);
    ch->closed = 1;
    pthread_cond_broadcast(&ch->can_send);
    pthread_cond_broadcast(&ch->can_recv);
    pthread_mutex_unlock(&ch->mu);
}

int smelt_channel_is_closed(smelt_channel_t* ch) {
    int closed;
    if (!ch) return 1;
    pthread_mutex_lock(&ch->mu);
    closed = ch->closed && ch->count == 0;
    pthread_mutex_unlock(&ch->mu);
    return closed;
}

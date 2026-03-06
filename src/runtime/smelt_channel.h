#ifndef SMELT_RUNTIME_CHANNEL_H
#define SMELT_RUNTIME_CHANNEL_H

#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct smelt_channel {
    void** buf;
    int cap;
    int head;
    int tail;
    int count;
    int closed;
    pthread_mutex_t mu;
    pthread_cond_t can_send;
    pthread_cond_t can_recv;
} smelt_channel;

/* Create a bounded FIFO channel. cap must be > 0. */
smelt_channel* smelt_channel_new(int cap);

/* Blocking send. Returns 0 on success, 1 if channel is closed, -1 on error. */
int smelt_channel_send(smelt_channel* ch, void* value);

/* Blocking receive. Returns message pointer; NULL when closed+drained or on error. */
void* smelt_channel_recv(smelt_channel* ch);

/* Non-blocking receive.
 *  1 => value written to *out
 *  0 => queue empty
 * -1 => channel closed and drained (or error)
 */
int smelt_channel_try_recv(smelt_channel* ch, void** out);

/* Close channel for sending; wakes blocked send/recv waiters. */
void smelt_channel_close(smelt_channel* ch);

/* Destroy channel and free queue storage. */
void smelt_channel_free(smelt_channel* ch);

#ifdef __cplusplus
}
#endif

#endif

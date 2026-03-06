#ifndef SMELT_RUNTIME_THREAD_H
#define SMELT_RUNTIME_THREAD_H

typedef void (*smelt_thread_fn)(void*);

int smelt_thread_spawn(smelt_thread_fn fn, void* arg);

#endif

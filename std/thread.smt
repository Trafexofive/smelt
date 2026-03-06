module thread

extern "smelt_thread.h" {
    int smelt_thread_spawn(any fn, any arg)

    int smelt_thread_start(any out, any fn, any arg)
    int smelt_thread_join(any t)

    int smelt_threadgroup_init(any tg)
    int smelt_threadgroup_spawn(any tg, any fn, any arg)
    int smelt_threadgroup_join(any tg)
    void smelt_threadgroup_destroy(any tg)

    int smelt_mutex_init(any mu)
    int smelt_mutex_lock(any mu)
    int smelt_mutex_unlock(any mu)
    int smelt_mutex_destroy(any mu)
}

int spawn(any fn, any arg) {
    return smelt_thread_spawn(fn, arg)
}

int start(any out, any fn, any arg) {
    return smelt_thread_start(out, fn, arg)
}

int join(any t) {
    return smelt_thread_join(t)
}

int group_init(any tg) {
    return smelt_threadgroup_init(tg)
}

int group_spawn(any tg, any fn, any arg) {
    return smelt_threadgroup_spawn(tg, fn, arg)
}

int group_join(any tg) {
    return smelt_threadgroup_join(tg)
}

void group_destroy(any tg) {
    smelt_threadgroup_destroy(tg)
}

int mutex_init(any mu) {
    return smelt_mutex_init(mu)
}

int mutex_lock(any mu) {
    return smelt_mutex_lock(mu)
}

int mutex_unlock(any mu) {
    return smelt_mutex_unlock(mu)
}

int mutex_destroy(any mu) {
    return smelt_mutex_destroy(mu)
}

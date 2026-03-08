module os

extern "unistd.h" {
    int sleep(int seconds)
}

int sleep_secs(int seconds) {
    return sleep(seconds)
}

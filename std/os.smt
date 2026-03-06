module os

extern "unistd.h" {
    int sleep(int seconds)
    int chdir(str path)
}

extern "stdlib.h" {
    str? getenv(str key)
}

int sleep_secs(int seconds) {
    return sleep(seconds)
}

int cd(str path) {
    return chdir(path)
}

str? env(str key) {
    return getenv(key)
}

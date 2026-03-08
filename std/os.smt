module os

// ============================================================================
// Smelt Standard Library - OS Module
// Operating system utilities: time, process info
// ============================================================================

extern "time.h" {
    int time(any t)
}

extern "unistd.h" {
    int sleep(int seconds)
    int getpid()
    str getlogin()
}

// Get current Unix timestamp (seconds since epoch)
int timestamp() {
    return time(null)
}

// Sleep for specified seconds
void sleep_secs(int seconds) {
    sleep(seconds)
}

// Get current process ID
int process_id() {
    return getpid()
}

// Get current username
str username() {
    return getlogin()
}

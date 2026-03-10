module os

// ============================================================================
// OS Module - Operating System Primitives
// Signal handling, process, environment, time, filesystem
// ============================================================================

extern "smelt_os.h" {
    // Signals
    void* smelt_signal(int signum, void* handler)
    str smelt_signal_name(int signum)
    void smelt_raise_signal(int signum)
    void smelt_block_signal(int signum)
    void smelt_unblock_signal(int signum)
    int smelt_signal_pending(int signum)
    
    // Process
    int smelt_getpid()
    int smelt_getppid()
    void smelt_exit(int code)
    void smelt_abort()
    
    // Environment
    str smelt_getenv(str name)
    int smelt_setenv(str name, str value, int overwrite)
    int smelt_unsetenv(str name)
    
    // Time
    int smelt_time_ms()
    int smelt_time_s()
    void smelt_sleep_ms(int ms)
    void smelt_sleep_us(int us)
    
    // Filesystem
    int smelt_file_exists(str path)
    int smelt_is_directory(str path)
    str smelt_getcwd()
    int smelt_chdir(str path)
    int smelt_mkdir(str path)
    int smelt_remove(str path)
}

// ============================================================================
// Signal Constants
// ============================================================================
const OS_SIGINT = 2
const OS_SIGTERM = 15
const OS_SIGHUP = 1
const OS_SIGQUIT = 3
const OS_SIGALRM = 14
const OS_SIGUSR1 = 10
const OS_SIGUSR2 = 12

// ============================================================================
// High-Level API
// ============================================================================

// Get process ID
int getpid() {
    return smelt_getpid()
}

// Get parent process ID
int getppid() {
    return smelt_getppid()
}

// Exit with code
void os_exit(int code) {
    smelt_exit(code)
}

// Get environment variable
str os_getenv(str name) {
    return smelt_getenv(name)
}

// Set environment variable
void os_setenv(str name, str value) {
    smelt_setenv(name, value, 1)
}

// Get current time in milliseconds
int time_ms() {
    return smelt_time_ms()
}

// Get current time in seconds
int time_s() {
    return smelt_time_s()
}

// Sleep for milliseconds
void os_sleep(int ms) {
    smelt_sleep_ms(ms)
}

// Check if file exists
int file_exists(str path) {
    return smelt_file_exists(path)
}

// Check if directory
int is_dir(str path) {
    return smelt_is_directory(path)
}

// Get current working directory
str cwd() {
    return smelt_getcwd()
}

// Change directory
int chdir(str path) {
    return smelt_chdir(path)
}

// Create directory
int mkdir(str path) {
    return smelt_mkdir(path)
}

// Remove file
int remove(str path) {
    return smelt_remove(path)
}

// Convert int to string
str int_to_str(int val) {
    // Simple int to string conversion
    if val == 0 { return "0" }

    neg = 0
    if val < 0 {
        neg = 1
        val = 0 - val
    }

    result = ""
    while val > 0 {
        digit = val % 10
        val = val / 10
        // Convert digit to char
        if digit == 0 { result = "0" + result }
        else if digit == 1 { result = "1" + result }
        else if digit == 2 { result = "2" + result }
        else if digit == 3 { result = "3" + result }
        else if digit == 4 { result = "4" + result }
        else if digit == 5 { result = "5" + result }
        else if digit == 6 { result = "6" + result }
        else if digit == 7 { result = "7" + result }
        else if digit == 8 { result = "8" + result }
        else if digit == 9 { result = "9" + result }
    }

    if neg != 0 {
        result = "-" + result
    }

    return result
}

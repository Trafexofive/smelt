#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include "smelt_runtime.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>

// ============================================================================
// Signal handling
// ============================================================================

smelt_signal_handler_t smelt_signal(int signum, smelt_signal_handler_t handler) {
    struct sigaction sa, old_sa;
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    if (sigaction(signum, &sa, &old_sa) < 0) {
        return SIG_ERR;
    }
    return old_sa.sa_handler;
}

const char* smelt_signal_name(int signum) {
    switch (signum) {
        case SIGINT:  return "SIGINT";
        case SIGTERM: return "SIGTERM";
        case SIGHUP:  return "SIGHUP";
        case SIGQUIT: return "SIGQUIT";
        case SIGALRM: return "SIGALRM";
        case SIGUSR1: return "SIGUSR1";
        case SIGUSR2: return "SIGUSR2";
        default:      return "UNKNOWN";
    }
}

void smelt_raise_signal(int signum) {
    raise(signum);
}

void smelt_block_signal(int signum) {
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, signum);
    sigprocmask(SIG_BLOCK, &set, NULL);
}

void smelt_unblock_signal(int signum) {
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, signum);
    sigprocmask(SIG_UNBLOCK, &set, NULL);
}

int smelt_signal_pending(int signum) {
    sigset_t set;
    sigemptyset(&set);
    sigpending(&set);
    return sigismember(&set, signum);
}

// ============================================================================
// Process
// ============================================================================

int smelt_getpid(void) {
    return getpid();
}

int smelt_getppid(void) {
    return getppid();
}

void smelt_exit(int code) {
    exit(code);
}

void smelt_abort(void) {
    abort();
}

// ============================================================================
// Environment
// ============================================================================

const char* smelt_getenv(const char* name) {
    return getenv(name);
}

int smelt_setenv(const char* name, const char* value, int overwrite) {
    return setenv(name, value, overwrite);
}

int smelt_unsetenv(const char* name) {
    return unsetenv(name);
}

// ============================================================================
// Time
// ============================================================================

long long smelt_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000 + (long long)tv.tv_usec / 1000;
}

long long smelt_time_s(void) {
    return (long long)time(NULL);
}

void smelt_sleep_ms(int ms) {
    usleep(ms * 1000);
}

void smelt_sleep_us(int us) {
    usleep(us);
}

// ============================================================================
// File system
// ============================================================================

int smelt_file_exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

int smelt_is_directory(const char* path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        return 0;
    }
    return S_ISDIR(st.st_mode);
}

static char g_cwd_buf[4096];

const char* smelt_getcwd(void) {
    if (getcwd(g_cwd_buf, sizeof(g_cwd_buf)) == NULL) {
        return "";
    }
    return g_cwd_buf;
}

int smelt_chdir(const char* path) {
    return chdir(path);
}

int smelt_mkdir(const char* path) {
    return mkdir(path, 0755);
}

int smelt_remove(const char* path) {
    return remove(path);
}

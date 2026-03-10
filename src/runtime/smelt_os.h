#ifndef SMELT_OS_H
#define SMELT_OS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <signal.h>
#include <stdlib.h>

// ============================================================================
// Signal handling
// ============================================================================

// Signal handler type
typedef void (*smelt_signal_handler_t)(int);

// Install signal handler
// Returns previous handler or SIG_ERR on error
smelt_signal_handler_t smelt_signal(int signum, smelt_signal_handler_t handler);

// Get signal name
const char* smelt_signal_name(int signum);

// Raise signal
void smelt_raise_signal(int signum);

// Block signal
void smelt_block_signal(int signum);

// Unblock signal
void smelt_unblock_signal(int signum);

// Check if signal is pending
int smelt_signal_pending(int signum);

// ============================================================================
// Process
// ============================================================================

// Get process ID
int smelt_getpid(void);

// Get parent process ID
int smelt_getppid(void);

// Exit process
void smelt_exit(int code);

// Abort process
void smelt_abort(void);

// ============================================================================
// Environment
// ============================================================================

// Get environment variable
const char* smelt_getenv(const char* name);

// Set environment variable
int smelt_setenv(const char* name, const char* value, int overwrite);

// Unset environment variable
int smelt_unsetenv(const char* name);

// ============================================================================
// Time
// ============================================================================

// Get current time in milliseconds
long long smelt_time_ms(void);

// Get current time in seconds
long long smelt_time_s(void);

// Sleep for milliseconds
void smelt_sleep_ms(int ms);

// Sleep for microseconds
void smelt_sleep_us(int us);

// ============================================================================
// File system
// ============================================================================

// Check if file exists
int smelt_file_exists(const char* path);

// Check if path is directory
int smelt_is_directory(const char* path);

// Get current working directory
const char* smelt_getcwd(void);

// Change directory
int smelt_chdir(const char* path);

// Create directory
int smelt_mkdir(const char* path);

// Remove file
int smelt_remove(const char* path);

// ============================================================================
// Common signals
// ============================================================================
#define SMELT_SIGINT  2   // Ctrl+C
#define SMELT_SIGTERM 15  // Termination
#define SMELT_SIGHUP  1   // Hangup
#define SMELT_SIGQUIT 3   // Quit
#define SMELT_SIGALRM 14  // Alarm
#define SMELT_SIGUSR1 10  // User-defined 1
#define SMELT_SIGUSR2 12  // User-defined 2

#ifdef __cplusplus
}
#endif

#endif // SMELT_OS_H

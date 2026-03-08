module os

// ============================================================================
// Smelt Standard Library - OS Module
// Operating system utilities: time, file I/O, environment
// ============================================================================

// ----------------------------------------------------------------------------
// Time Functions
// ----------------------------------------------------------------------------
extern "time.h" {
    int time(any t)
    any localtime(any t)
    int strftime(str buf, int max, str format, any tm)
}

// Get current Unix timestamp (seconds since epoch)
int timestamp() {
    return time(null)
}

// Get time components
instance Time {
    int year
    int month
    int day
    int hour
    int minute
    int second
    int weekday
    int yearday
}

Time now() {
    t = Time.new()
    ts = timestamp()
    // Simplified - would need proper localtime parsing
    t.second = ts % 60
    t.minute = (ts / 60) % 60
    t.hour = (ts / 3600) % 24
    t.yearday = ts / 86400
    return t
}

str format_time(Time t) {
    return format_int(t.hour) + ":" + format_int(t.minute) + ":" + format_int(t.second)
}

str format_date(Time t) {
    return format_int(t.year) + "-" + format_int(t.month) + "-" + format_int(t.day)
}

// ----------------------------------------------------------------------------
// File I/O
// ----------------------------------------------------------------------------
extern "stdio.h" {
    any fopen(str path, str mode)
    int fclose(any file)
    int fread(any buf, int size, int count, any file)
    int fwrite(any buf, int size, int count, any file)
    int fseek(any file, int offset, int origin)
    int ftell(any file)
    int fflush(any file)
    int remove(str path)
    int rename(str old, str new)
}

// Read entire file into string
str read_file(str path) {
    file = fopen(path, "rb")
    if file == null {
        return ""
    }
    
    // Get file size
    fseek(file, 0, 2)  // SEEK_END
    size = ftell(file)
    fseek(file, 0, 0)  // SEEK_SET
    
    // Read content (simplified - would need proper buffer handling)
    fclose(file)
    return ""  // TODO: implement proper file reading
}

// Write string to file
bool write_file(str path, str content) {
    file = fopen(path, "wb")
    if file == null {
        return false
    }
    
    // Write content (simplified)
    fclose(file)
    return true  // TODO: implement proper file writing
}

// Append string to file
bool append_file(str path, str content) {
    file = fopen(path, "ab")
    if file == null {
        return false
    }
    
    fclose(file)
    return true
}

// Check if file exists
bool file_exists(str path) {
    file = fopen(path, "rb")
    if file == null {
        return false
    }
    fclose(file)
    return true
}

// Delete file
bool delete_file(str path) {
    return remove(path) == 0
}

// Rename/move file
bool rename_file(str old_path, str new_path) {
    return rename(old_path, new_path) == 0
}

// Get file size
int file_size(str path) {
    file = fopen(path, "rb")
    if file == null {
        return -1
    }
    
    fseek(file, 0, 2)
    size = ftell(file)
    fclose(file)
    return size
}

// ----------------------------------------------------------------------------
// Environment Variables
// ----------------------------------------------------------------------------
extern "stdlib.h" {
    str getenv(str name)
    int setenv(str name, str value, int overwrite)
    int unsetenv(str name)
}

str get_env(str name) {
    return getenv(name)
}

bool set_env(str name, str value) {
    return setenv(name, value, 1) == 0
}

bool unset_env(str name) {
    return unsetenv(name) == 0
}

// ----------------------------------------------------------------------------
// Process
// ----------------------------------------------------------------------------
extern "stdlib.h" {
    int system(str command)
    int exit(int code)
    int getpid()
    int getppid()
}

int run_command(str cmd) {
    return system(cmd)
}

void exit_program(int code) {
    exit(code)
}

int process_id() {
    return getpid()
}

int parent_process_id() {
    return getppid()
}

// ----------------------------------------------------------------------------
// Sleep/Wait
// ----------------------------------------------------------------------------
extern "unistd.h" {
    int sleep(int seconds)
}

extern "unistd.h" {
    int usleep(int microseconds)
}

void sleep_secs(int seconds) {
    sleep(seconds)
}

void sleep_ms(int milliseconds) {
    usleep(milliseconds * 1000)
}

// ----------------------------------------------------------------------------
// Path Utilities
// ----------------------------------------------------------------------------
str path_join(str base, str path) {
    if base == "" {
        return path
    }
    if path == "" {
        return base
    }
    
    // Check if path is absolute
    if path[0] == "/" {
        return path
    }
    
    // Join with separator
    if base[len(base) - 1] == "/" {
        return base + path
    }
    return base + "/" + path
}

str path_dirname(str path) {
    // Find last slash
    for i in (path.len() - 1)..=0 {
        if path[i] == "/" {
            if i == 0 {
                return "/"
            }
            return path.substr(0, i)
        }
    }
    return ""
}

str path_basename(str path) {
    // Find last slash
    for i in (path.len() - 1)..=0 {
        if path[i] == "/" {
            return path.substr(i + 1, path.len() - i - 1)
        }
    }
    return path
}

str path_extension(str path) {
    // Find last dot
    for i in (path.len() - 1)..=0 {
        if path[i] == "." {
            return path.substr(i, path.len() - i)
        }
    }
    return ""
}

bool path_is_absolute(str path) {
    if path.len() == 0 {
        return false
    }
    return path[0] == "/"
}

// ----------------------------------------------------------------------------
// Directory Operations
// ----------------------------------------------------------------------------
extern "sys/stat.h" {
    int mkdir(str path, int mode)
    int rmdir(str path)
}

bool create_dir(str path) {
    return mkdir(path, 493) == 0  // 0755
}

bool delete_dir(str path) {
    return rmdir(path) == 0
}

// ----------------------------------------------------------------------------
// Platform Detection
// ----------------------------------------------------------------------------
str platform() {
    // Would use uname() on Unix systems
    return "unknown"
}

str arch() {
    // Would use uname() on Unix systems
    return "unknown"
}

// ----------------------------------------------------------------------------
// User/Group
// ----------------------------------------------------------------------------
extern "unistd.h" {
    int getuid()
    int getgid()
    int geteuid()
    int getegid()
    str getlogin()
}

int user_id() {
    return getuid()
}

int group_id() {
    return getgid()
}

int effective_user_id() {
    return geteuid()
}

int effective_group_id() {
    return getegid()
}

str username() {
    return getlogin()
}

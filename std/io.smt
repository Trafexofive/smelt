module io

// ============================================================================
// I/O Module - Console and File I/O
// ============================================================================

extern "stdio.h" {
    int printf(str format)
    any fopen(str path, str mode)
    int fclose(any file)
    int fflush(any file)
    int fseek(any file, int offset, int origin)
    int ftell(any file)
    int feof(any file)
}

extern "unistd.h" {
    int close(int fd)
}

// ----------------------------------------------------------------------------
// Standard Streams
// ----------------------------------------------------------------------------

// Print to stdout
void print(str msg) {
    // Handled by compiler as builtin
}

// Print with format
void printf(str format) {
    printf(format)
}

// Print line (with newline)
void println(str msg) {
    print(msg + "\n")
}

// Print error to stderr
void print_err(str msg) {
    // Would need stderr handle
    print(msg)
}

// Read line from stdin
str readline() {
    // Simplified - would need buffer management
    return ""
}

// Read character from stdin
int readchar() {
    // Simplified
    return 0
}

// Wait for enter key
void wait_enter() {
    print("Press Enter to continue...")
    readline()
}

// ----------------------------------------------------------------------------
// File Operations
// ----------------------------------------------------------------------------

// File handle instance
instance File {
    any handle
    str path
    str mode
    bool is_open
}

// Open file
File open(str path, str mode) {
    file = File.new()
    file.handle = fopen(path, mode)
    file.path = path
    file.mode = mode
    file.is_open = file.handle != null
    return file
}

// Close file
void close(File file) {
    if file.is_open {
        fclose(file.handle)
        file.is_open = false
    }
}

// Read entire file
str read_file(str path) {
    file = open(path, "r")
    if !file.is_open {
        return ""
    }
    // Simplified - would need proper reading
    close(file)
    return ""
}

// Write file
bool write_file(str path, str content) {
    file = open(path, "w")
    if !file.is_open {
        return false
    }
    // Simplified - would need proper writing
    close(file)
    return true
}

// Append to file
bool append_file(str path, str content) {
    file = open(path, "a")
    if !file.is_open {
        return false
    }
    // Simplified
    close(file)
    return true
}

// Check if file exists
bool file_exists(str path) {
    file = open(path, "r")
    if file.is_open {
        close(file)
        return true
    }
    return false
}

// Delete file
bool delete_file(str path) {
    // Would need remove() from stdio
    return false
}

// Get file size
int file_size(str path) {
    file = open(path, "r")
    if !file.is_open {
        return -1
    }
    fseek(file.handle, 0, 2)  // SEEK_END
    size = ftell(file.handle)
    close(file)
    return size
}

// Copy file
bool copy_file(str src, str dest) {
    content = read_file(src)
    if content == "" {
        return false
    }
    return write_file(dest, content)
}

// ----------------------------------------------------------------------------
// File Instance Methods
// ----------------------------------------------------------------------------

// Read line from file
str File.readline(File self) {
    // Simplified
    return ""
}

// Read all lines
str[] File.readlines(File self) {
    // Simplified
    return []
}

// Write line to file
void File.writeline(File self, str line) {
    // Simplified
}

// Seek to position
void File.seek(File self, int pos) {
    if self.is_open {
        fseek(self.handle, pos, 0)
    }
}

// Get current position
int File.tell(File self) {
    if self.is_open {
        return ftell(self.handle)
    }
    return -1
}

// Check if at end of file
bool File.eof(File self) {
    if self.is_open {
        return feof(self.handle) != 0
    }
    return true
}

// Flush buffer
void File.flush(File self) {
    if self.is_open {
        fflush(self.handle)
    }
}

// ----------------------------------------------------------------------------
// Path Utilities
// ----------------------------------------------------------------------------

// Get directory name
str dirname(str path) {
    // Find last slash
    len = len(path)
    for i in (len - 1)..=0 {
        if path[i] == "/" {
            if i == 0 {
                return "/"
            }
            return path.substr(0, i)
        }
    }
    return ""
}

// Get base name
str basename(str path) {
    len = len(path)
    for i in (len - 1)..=0 {
        if path[i] == "/" {
            return path.substr(i + 1, len - i - 1)
        }
    }
    return path
}

// Get extension
str extension(str path) {
    len = len(path)
    for i in (len - 1)..=0 {
        if path[i] == "." {
            return path.substr(i, len - i)
        }
    }
    return ""
}

// Join paths
str join_path(str base, str path) {
    if base == "" {
        return path
    }
    if path == "" {
        return base
    }
    if path[0] == "/" {
        return path
    }
    if base[len(base) - 1] == "/" {
        return base + path
    }
    return base + "/" + path
}

// Check if path is absolute
bool is_absolute(str path) {
    if len(path) == 0 {
        return false
    }
    return path[0] == "/"
}

// ----------------------------------------------------------------------------
// Console Utilities
// ----------------------------------------------------------------------------

// Clear screen
void clear_screen() {
    print("\x1b[2J\x1b[H")
}

// Move cursor
void move_cursor(int row, int col) {
    print("\x1b[" + format_int(row) + ";" + format_int(col) + "H")
}

// Hide cursor
void hide_cursor() {
    print("\x1b[?25l")
}

// Show cursor
void show_cursor() {
    print("\x1b[?25h")
}

// Set text color
void set_color(int fg, int bg) {
    print("\x1b[" + format_int(fg) + ";" + format_int(bg + 10) + "m")
}

// Reset colors
void reset_color() {
    print("\x1b[0m")
}

// Beep
void beep() {
    print("\x07")
}

#ifndef SMELT_TUI_H
#define SMELT_TUI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

// ============================================================================
// TUI Color Definitions (ANSI)
// ============================================================================
#define TUI_BLACK       0
#define TUI_RED         1
#define TUI_GREEN       2
#define TUI_YELLOW      3
#define TUI_BLUE        4
#define TUI_MAGENTA     5
#define TUI_CYAN        6
#define TUI_WHITE       7
#define TUI_DEFAULT     9

// ============================================================================
// TUI Buffer - GC-managed text buffer
// ============================================================================
typedef struct tui_buffer {
    char** lines;           // Array of line strings
    int line_count;         // Number of lines
    int capacity;           // Line array capacity
    int max_width;          // Maximum line width
} tui_buffer_t;

// ============================================================================
// TUI Window - GC-managed window structure
// ============================================================================
typedef struct tui_window {
    int x, y;               // Position (top-left)
    int width, height;      // Dimensions
    int fg_color;           // Foreground color (0-9)
    int bg_color;           // Background color (0-9)
    int border;             // Has border (0/1)
    char* title;            // Window title (GC-managed)
    tui_buffer_t* buffer;   // Text buffer (GC-managed)
    int cursor_x, cursor_y; // Cursor position in window
    int visible;            // Is window visible
} tui_window_t;

// ============================================================================
// TUI Application - GC-managed app state
// ============================================================================
typedef struct tui_app {
    tui_window_t** windows; // Array of windows (GC-managed)
    int window_count;       // Number of windows
    int window_capacity;    // Window array capacity
    int focused_idx;        // Index of focused window
    int running;            // Application running flag
    char* status_text;      // Status bar text (GC-managed)
    int last_key;           // Last key pressed
    int term_width;         // Terminal width
    int term_height;        // Terminal height
} tui_app_t;

// ============================================================================
// Core TUI Functions
// ============================================================================

// Initialize TUI system (enter raw mode, hide cursor)
tui_app_t* tui_app_new(void);

// Cleanup and exit TUI (restore terminal)
void tui_app_free(tui_app_t* app);

// Run the main event loop
void tui_app_run(tui_app_t* app);

// Stop the event loop
void tui_app_stop(tui_app_t* app);

// Check if app is running
int tui_app_running(tui_app_t* app);

// Set running state
void tui_app_set_running(tui_app_t* app, int running);

// ============================================================================
// Window Functions
// ============================================================================

// Create a new window (GC-managed)
tui_window_t* tui_window_new(tui_app_t* app, int x, int y, int width, int height);

// Free a window
void tui_window_free(tui_app_t* app, tui_window_t* win);

// Set window title (GC-managed string)
void tui_window_set_title(tui_window_t* win, const char* title);

// Set window colors
void tui_window_set_colors(tui_window_t* win, int fg, int bg);

// Enable/disable border
void tui_window_set_border(tui_window_t* win, int enabled);

// Clear window buffer
void tui_window_clear(tui_window_t* win);

// Show/hide window
void tui_window_set_visible(tui_window_t* win, int visible);

// ============================================================================
// Buffer Functions
// ============================================================================

// Create new buffer
tui_buffer_t* tui_buffer_new(int max_width);

// Free buffer
void tui_buffer_free(tui_buffer_t* buf);

// Clear buffer
void tui_buffer_clear(tui_buffer_t* buf);

// Append line to buffer (GC-managed string)
void tui_buffer_append(tui_buffer_t* buf, const char* line);

// Get line count
int tui_buffer_line_count(tui_buffer_t* buf);

// Get line at index
const char* tui_buffer_get_line(tui_buffer_t* buf, int index);

// ============================================================================
// Text Output Functions
// ============================================================================

// Print text to window buffer
void tui_window_print(tui_window_t* win, const char* text);

// Print formatted text to window buffer
void tui_window_printf(tui_window_t* win, const char* format, int value);

// Move cursor in window
void tui_window_move_cursor(tui_window_t* win, int x, int y);

// ============================================================================
// Rendering Functions
// ============================================================================

// Clear entire screen
void tui_screen_clear(void);

// Move cursor to position
void tui_cursor_move(int x, int y);

// Hide cursor
void tui_cursor_hide(void);

// Show cursor
void tui_cursor_show(void);

// Set foreground color
void tui_set_fg(int color);

// Set background color
void tui_set_bg(int color);

// Reset colors
void tui_reset_colors(void);

// Draw window border with title
void tui_draw_window(tui_window_t* win);

// Render all windows in app
void tui_render_app(tui_app_t* app);

// Refresh screen (flush output)
void tui_refresh(void);

// ============================================================================
// Input Functions
// ============================================================================

// Read a single character (blocking, with escape sequence handling)
int tui_read_key(void);

// Check if key is available (non-blocking)
int tui_kbhit(void);

// Get last key pressed from app
int tui_app_get_key(tui_app_t* app);

// Set echo mode
void tui_set_echo(int enabled);

// ============================================================================
// Utility Functions
// ============================================================================

// Get terminal size
void tui_get_term_size(int* width, int* height);

// Sleep (milliseconds)
void tui_sleep(int ms);

// Beep
void tui_beep(void);

// Clear to end of line
void tui_clear_eol(void);

// Bold on/off
void tui_set_bold(int enabled);

#ifdef __cplusplus
}
#endif

#endif // SMELT_TUI_H

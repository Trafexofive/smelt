#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include "smelt_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <stdarg.h>

// ============================================================================
// ANSI Escape Codes
// ============================================================================
#define ANSI_CLEAR_SCREEN       "\033[2J"
#define ANSI_CLEAR_EOL          "\033[K"
#define ANSI_CURSOR_HOME        "\033[H"
#define ANSI_CURSOR_HIDE        "\033[?25l"
#define ANSI_CURSOR_SHOW        "\033[?25h"
#define ANSI_RESET              "\033[0m"
#define ANSI_BOLD               "\033[1m"
#define ANSI_DIM                "\033[2m"
#define ANSI_REVERSE            "\033[7m"

// ANSI Colors (foreground)
#define ANSI_FG_BLACK           "\033[30m"
#define ANSI_FG_RED             "\033[31m"
#define ANSI_FG_GREEN           "\033[32m"
#define ANSI_FG_YELLOW          "\033[33m"
#define ANSI_FG_BLUE            "\033[34m"
#define ANSI_FG_MAGENTA         "\033[35m"
#define ANSI_FG_CYAN            "\033[36m"
#define ANSI_FG_WHITE           "\033[37m"
#define ANSI_FG_DEFAULT         "\033[39m"

// ANSI Colors (background)
#define ANSI_BG_BLACK           "\033[40m"
#define ANSI_BG_RED             "\033[41m"
#define ANSI_BG_GREEN           "\033[42m"
#define ANSI_BG_YELLOW          "\033[43m"
#define ANSI_BG_BLUE            "\033[44m"
#define ANSI_BG_MAGENTA         "\033[45m"
#define ANSI_BG_CYAN            "\033[46m"
#define ANSI_BG_WHITE           "\033[47m"
#define ANSI_BG_DEFAULT         "\033[49m"

// Box drawing characters (UTF-8)
#define BOX_TOP_LEFT            "┌"
#define BOX_TOP_RIGHT           "┐"
#define BOX_BOTTOM_LEFT         "└"
#define BOX_BOTTOM_RIGHT        "┘"
#define BOX_HORIZONTAL          "─"
#define BOX_VERTICAL            "│"

// ============================================================================
// Global state
// ============================================================================
static struct termios g_orig_termios;
static int g_termios_saved = 0;

// ============================================================================
// Terminal Setup
// ============================================================================
static void restore_terminal(void) {
    if (g_termios_saved) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
        printf(ANSI_CURSOR_SHOW);
        printf(ANSI_RESET);
        fflush(stdout);
        g_termios_saved = 0;
    }
}

static void setup_terminal(void) {
    if (g_termios_saved) return;
    
    struct termios raw;
    tcgetattr(STDIN_FILENO, &g_orig_termios);
    raw = g_orig_termios;
    
    // Raw mode
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    
    // Read timeout
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    g_termios_saved = 1;
    
    // Setup cleanup handler
    atexit(restore_terminal);
}

// ============================================================================
// Color Helpers
// ============================================================================
static const char* fg_colors[] = {
    ANSI_FG_BLACK, ANSI_FG_RED, ANSI_FG_GREEN, ANSI_FG_YELLOW,
    ANSI_FG_BLUE, ANSI_FG_MAGENTA, ANSI_FG_CYAN, ANSI_FG_WHITE,
    "", ANSI_FG_DEFAULT
};

static const char* bg_colors[] = {
    ANSI_BG_BLACK, ANSI_BG_RED, ANSI_BG_GREEN, ANSI_BG_YELLOW,
    ANSI_BG_BLUE, ANSI_BG_MAGENTA, ANSI_BG_CYAN, ANSI_BG_WHITE,
    "", ANSI_BG_DEFAULT
};

// ============================================================================
// Core TUI Functions
// ============================================================================

tui_app_t* tui_app_new(void) {
    setup_terminal();
    
    tui_app_t* app = (tui_app_t*)malloc(sizeof(tui_app_t));
    if (!app) return NULL;
    
    app->windows = NULL;
    app->window_count = 0;
    app->window_capacity = 0;
    app->focused_idx = -1;
    app->running = 1;
    app->status_text = NULL;
    app->last_key = 0;
    
    tui_get_term_size(&app->term_width, &app->term_height);
    
    // Hide cursor and clear screen
    printf(ANSI_CURSOR_HIDE);
    printf(ANSI_CLEAR_SCREEN);
    fflush(stdout);
    
    return app;
}

void tui_app_free(tui_app_t* app) {
    if (!app) return;
    
    // Free all windows
    for (int i = 0; i < app->window_count; i++) {
        if (app->windows[i]) {
            if (app->windows[i]->title) free(app->windows[i]->title);
            if (app->windows[i]->buffer) tui_buffer_free(app->windows[i]->buffer);
            free(app->windows[i]);
        }
    }
    free(app->windows);
    
    if (app->status_text) free(app->status_text);
    free(app);
    
    restore_terminal();
}

void tui_app_run(tui_app_t* app) {
    if (!app) return;
    
    app->running = 1;
    
    while (app->running) {
        // Clear and render
        printf(ANSI_CURSOR_HOME);
        printf(ANSI_CLEAR_SCREEN);
        
        tui_render_app(app);
        
        // Draw status bar
        if (app->status_text) {
            tui_cursor_move(0, app->term_height - 1);
            printf(ANSI_REVERSE);
            printf("%-*s", app->term_width, app->status_text);
            printf(ANSI_RESET);
        }
        
        tui_cursor_move(0, 0);
        tui_refresh();
        
        // Read input
        int ch = tui_read_key();
        if (ch != -1) {
            app->last_key = ch;
            
            // Check for quit keys
            if (ch == 'q' || ch == 27) {  // 'q' or ESC
                app->running = 0;
            }
        }
    }
}

void tui_app_stop(tui_app_t* app) {
    if (app) app->running = 0;
}

int tui_app_running(tui_app_t* app) {
    return app ? app->running : 0;
}

void tui_app_set_running(tui_app_t* app, int running) {
    if (app) app->running = running;
}

// ============================================================================
// Window Functions
// ============================================================================

tui_window_t* tui_window_new(tui_app_t* app, int x, int y, int width, int height) {
    if (!app) return NULL;
    
    tui_window_t* win = (tui_window_t*)calloc(1, sizeof(tui_window_t));
    if (!win) return NULL;
    
    win->x = x;
    win->y = y;
    win->width = width;
    win->height = height;
    win->fg_color = TUI_WHITE;
    win->bg_color = TUI_DEFAULT;
    win->border = 1;
    win->title = NULL;
    win->buffer = tui_buffer_new(width - 2);
    win->cursor_x = 0;
    win->cursor_y = 0;
    win->visible = 1;
    
    // Add to app's window list
    if (app->window_count >= app->window_capacity) {
        int new_cap = app->window_capacity == 0 ? 8 : app->window_capacity * 2;
        tui_window_t** new_windows = (tui_window_t**)realloc(app->windows, new_cap * sizeof(tui_window_t*));
        if (!new_windows) {
            free(win);
            return NULL;
        }
        app->windows = new_windows;
        app->window_capacity = new_cap;
    }
    app->windows[app->window_count++] = win;
    
    if (app->focused_idx == -1) {
        app->focused_idx = 0;
    }
    
    return win;
}

void tui_window_free(tui_app_t* app, tui_window_t* win) {
    if (!win) return;
    
    // Remove from app's window list
    if (app) {
        for (int i = 0; i < app->window_count; i++) {
            if (app->windows[i] == win) {
                for (int j = i; j < app->window_count - 1; j++) {
                    app->windows[j] = app->windows[j + 1];
                }
                app->window_count--;
                if (app->focused_idx >= app->window_count) {
                    app->focused_idx = app->window_count - 1;
                }
                break;
            }
        }
    }
    
    if (win->title) free(win->title);
    if (win->buffer) tui_buffer_free(win->buffer);
    free(win);
}

void tui_window_set_title(tui_window_t* win, const char* title) {
    if (!win) return;
    if (win->title) free(win->title);
    win->title = title ? strdup(title) : NULL;
}

void tui_window_set_colors(tui_window_t* win, int fg, int bg) {
    if (!win) return;
    win->fg_color = fg;
    win->bg_color = bg;
}

void tui_window_set_border(tui_window_t* win, int enabled) {
    if (!win) return;
    win->border = enabled;
}

void tui_window_clear(tui_window_t* win) {
    if (!win || !win->buffer) return;
    tui_buffer_clear(win->buffer);
    win->cursor_x = 0;
    win->cursor_y = 0;
}

void tui_window_set_visible(tui_window_t* win, int visible) {
    if (!win) return;
    win->visible = visible;
}

// ============================================================================
// Buffer Functions
// ============================================================================

tui_buffer_t* tui_buffer_new(int max_width) {
    tui_buffer_t* buf = (tui_buffer_t*)calloc(1, sizeof(tui_buffer_t));
    if (!buf) return NULL;
    
    buf->lines = NULL;
    buf->line_count = 0;
    buf->capacity = 0;
    buf->max_width = max_width > 0 ? max_width : 80;
    
    return buf;
}

void tui_buffer_free(tui_buffer_t* buf) {
    if (!buf) return;
    
    for (int i = 0; i < buf->line_count; i++) {
        if (buf->lines[i]) free(buf->lines[i]);
    }
    free(buf->lines);
    free(buf);
}

void tui_buffer_clear(tui_buffer_t* buf) {
    if (!buf) return;
    
    for (int i = 0; i < buf->line_count; i++) {
        if (buf->lines[i]) free(buf->lines[i]);
    }
    free(buf->lines);
    buf->lines = NULL;
    buf->line_count = 0;
    buf->capacity = 0;
}

void tui_buffer_append(tui_buffer_t* buf, const char* line) {
    if (!buf || !line) return;
    
    // Expand if needed
    if (buf->line_count >= buf->capacity) {
        int new_cap = buf->capacity == 0 ? 16 : buf->capacity * 2;
        char** new_lines = (char**)realloc(buf->lines, new_cap * sizeof(char*));
        if (!new_lines) return;
        buf->lines = new_lines;
        buf->capacity = new_cap;
    }
    
    buf->lines[buf->line_count++] = strdup(line);
}

int tui_buffer_line_count(tui_buffer_t* buf) {
    return buf ? buf->line_count : 0;
}

const char* tui_buffer_get_line(tui_buffer_t* buf, int index) {
    if (!buf || index < 0 || index >= buf->line_count) return "";
    return buf->lines[index];
}

// ============================================================================
// Text Output Functions
// ============================================================================

void tui_window_print(tui_window_t* win, const char* text) {
    if (!win || !win->buffer || !text) return;
    tui_buffer_append(win->buffer, text);
}

void tui_window_printf(tui_window_t* win, const char* format, int value) {
    if (!win || !format) return;
    
    char buffer[256];
    snprintf(buffer, sizeof(buffer), format, value);
    tui_window_print(win, buffer);
}

void tui_window_move_cursor(tui_window_t* win, int x, int y) {
    if (!win) return;
    win->cursor_x = x;
    win->cursor_y = y;
}

// ============================================================================
// Rendering Functions
// ============================================================================

void tui_screen_clear(void) {
    printf(ANSI_CLEAR_SCREEN);
}

void tui_cursor_move(int x, int y) {
    printf("\033[%d;%dH", y + 1, x + 1);
}

void tui_cursor_hide(void) {
    printf(ANSI_CURSOR_HIDE);
}

void tui_cursor_show(void) {
    printf(ANSI_CURSOR_SHOW);
}

void tui_set_fg(int color) {
    if (color >= 0 && color <= 9) {
        printf("%s", fg_colors[color]);
    }
}

void tui_set_bg(int color) {
    if (color >= 0 && color <= 9) {
        printf("%s", bg_colors[color]);
    }
}

void tui_reset_colors(void) {
    printf(ANSI_RESET);
}

void tui_draw_window(tui_window_t* win) {
    if (!win || !win->visible) return;
    
    int x = win->x, y = win->y, w = win->width, h = win->height;
    
    // Set colors
    tui_set_fg(win->fg_color);
    tui_set_bg(win->bg_color);
    
    if (win->border) {
        // Draw corners
        tui_cursor_move(x, y);
        printf(BOX_TOP_LEFT);
        tui_cursor_move(x + w - 1, y);
        printf(BOX_TOP_RIGHT);
        tui_cursor_move(x, y + h - 1);
        printf(BOX_BOTTOM_LEFT);
        tui_cursor_move(x + w - 1, y + h - 1);
        printf(BOX_BOTTOM_RIGHT);
        
        // Draw horizontal lines
        for (int i = 1; i < w - 1; i++) {
            tui_cursor_move(x + i, y);
            printf(BOX_HORIZONTAL);
            tui_cursor_move(x + i, y + h - 1);
            printf(BOX_HORIZONTAL);
        }
        
        // Draw vertical lines
        for (int i = 1; i < h - 1; i++) {
            tui_cursor_move(x, y + i);
            printf(BOX_VERTICAL);
            tui_cursor_move(x + w - 1, y + i);
            printf(BOX_VERTICAL);
        }
        
        // Draw title
        if (win->title) {
            int title_len = strlen(win->title);
            int title_x = x + (w - title_len - 2) / 2;
            tui_cursor_move(title_x, y);
            printf(" %s ", win->title);
        }
    }
    
    // Draw buffer content
    if (win->buffer) {
        int start_y = win->border ? y + 1 : y;
        int start_x = win->border ? x + 1 : x;
        int max_lines = win->border ? h - 2 : h;
        
        for (int i = 0; i < win->buffer->line_count && i < max_lines; i++) {
            const char* line = tui_buffer_get_line(win->buffer, i);
            tui_cursor_move(start_x, start_y + i);
            printf("%-*.*s", w - (win->border ? 2 : 0), w - (win->border ? 2 : 0), line);
        }
    }
    
    tui_reset_colors();
}

void tui_render_app(tui_app_t* app) {
    if (!app) return;
    
    for (int i = 0; i < app->window_count; i++) {
        if (app->windows[i]) {
            tui_draw_window(app->windows[i]);
        }
    }
}

void tui_refresh(void) {
    fflush(stdout);
}

// ============================================================================
// Input Functions
// ============================================================================

int tui_read_key(void) {
    unsigned char c;
    int n = read(STDIN_FILENO, &c, 1);
    
    if (n == -1) return -1;
    if (n == 0) return -1;
    
    // Handle escape sequences
    if (c == 27) {
        char seq[3];
        if (read(STDIN_FILENO, &seq[0], 1) != 1) return 27;
        if (read(STDIN_FILENO, &seq[1], 1) != 1) return 27;
        
        if (seq[0] == '[') {
            if (seq[1] >= '0' && seq[1] <= '9') {
                // Extended escape sequence
                if (read(STDIN_FILENO, &seq[2], 1) != 1) return 27;
                if (seq[2] == '~') {
                    switch (seq[1]) {
                        case '1': return 339; // Home
                        case '4': return 340; // End
                        case '5': return 337; // Page Up
                        case '6': return 338; // Page Down
                        case '3': return 127; // Delete
                    }
                }
            } else {
                switch (seq[1]) {
                    case 'A': return 259; // Up
                    case 'B': return 258; // Down
                    case 'C': return 261; // Right
                    case 'D': return 260; // Left
                }
            }
        }
        return 27;
    }
    
    return c;
}

int tui_kbhit(void) {
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

int tui_app_get_key(tui_app_t* app) {
    return app ? app->last_key : -1;
}

void tui_set_echo(int enabled) {
    (void)enabled;  // Handled by terminal setup
}

// ============================================================================
// Utility Functions
// ============================================================================

void tui_get_term_size(int* width, int* height) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        if (width) *width = ws.ws_col;
        if (height) *height = ws.ws_row;
    } else {
        if (width) *width = 80;
        if (height) *height = 24;
    }
}

void tui_sleep(int ms) {
    usleep(ms * 1000);
}

void tui_beep(void) {
    printf("\007");
    fflush(stdout);
}

void tui_clear_eol(void) {
    printf(ANSI_CLEAR_EOL);
}

void tui_set_bold(int enabled) {
    if (enabled) {
        printf(ANSI_BOLD);
    } else {
        printf(ANSI_DIM);
    }
}

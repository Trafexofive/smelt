#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include "smelt_term.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <signal.h>

// ============================================================================
// ANSI Escape Codes
// ============================================================================
#define ESC "\033"
#define CSI ESC "["

#define ANSI_RESET      CSI "0m"
#define ANSI_BOLD       CSI "1m"
#define ANSI_DIM        CSI "2m"
#define ANSI_REVERSE    CSI "7m"
#define ANSI_HIDE       CSI "?25l"
#define ANSI_SHOW       CSI "?25h"
#define ANSI_CLEAR      CSI "2J"
#define ANSI_CLREOL     CSI "K"
#define ANSI_HOME       CSI "H"

// Colors
static const char* FG[] = {
    CSI "30m", CSI "31m", CSI "32m", CSI "33m",
    CSI "34m", CSI "35m", CSI "36m", CSI "37m",
    "", CSI "39m"
};

static const char* BG[] = {
    CSI "40m", CSI "41m", CSI "42m", CSI "43m",
    CSI "44m", CSI "45m", CSI "46m", CSI "47m",
    "", CSI "49m"
};

// Box drawing (UTF-8)
#define BOX_TL "┌"
#define BOX_TR "┐"
#define BOX_BL "└"
#define BOX_BR "┘"
#define BOX_H  "─"
#define BOX_V  "│"

// ============================================================================
// Global state
// ============================================================================
static struct termios g_orig_termios;
static int g_saved = 0;
static int g_sig_received = 0;

// Signal handler for cleanup
static void term_signal_handler(int sig) {
    (void)sig;  // Just need to know a signal was received
    g_sig_received = 1;
}

// Cleanup on exit (including signals)
static void term_cleanup(void) {
    if (g_saved) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
        fputs(ANSI_SHOW, stdout);
        fputs(ANSI_RESET, stdout);
        fflush(stdout);
        g_saved = 0;
    }
    if (g_sig_received) {
        signal(SIGINT, SIG_DFL);
        raise(SIGINT);
    }
}

// ============================================================================
// Terminal setup
// ============================================================================
void term_enter_raw(void) {
    if (g_saved) return;

    struct termios raw;
    tcgetattr(STDIN_FILENO, &g_orig_termios);
    raw = g_orig_termios;

    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN);
    // Keep ISIG so Ctrl+C works
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    g_saved = 1;

    fputs(ANSI_HIDE, stdout);
    fflush(stdout);

    // Setup signal handlers
    signal(SIGINT, term_signal_handler);
    signal(SIGTERM, term_signal_handler);

    // Register cleanup
    atexit(term_cleanup);
}

void term_exit_raw(void) {
    if (!g_saved) return;
    
    fputs(ANSI_SHOW, stdout);
    fputs(ANSI_RESET, stdout);
    fflush(stdout);
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
    g_saved = 0;
}

// ============================================================================
// Cursor
// ============================================================================
void term_cursor_home(void) {
    fputs(ANSI_HOME, stdout);
}

void term_cursor_goto(int x, int y) {
    printf(CSI "%d;%dH", y + 1, x + 1);
}

void term_cursor_up(int n) {
    printf(CSI "%dA", n);
}

void term_cursor_down(int n) {
    printf(CSI "%dB", n);
}

void term_cursor_left(int n) {
    printf(CSI "%dD", n);
}

void term_cursor_right(int n) {
    printf(CSI "%dC", n);
}

void term_cursor_hide(void) {
    fputs(ANSI_HIDE, stdout);
}

void term_cursor_show(void) {
    fputs(ANSI_SHOW, stdout);
}

// ============================================================================
// Screen
// ============================================================================
void term_clear(void) {
    fputs(ANSI_CLEAR, stdout);
    term_cursor_home();
}

void term_clear_line(void) {
    fputs(CSI "2K", stdout);
}

void term_clear_eol(void) {
    fputs(ANSI_CLREOL, stdout);
}

// ============================================================================
// Colors
// ============================================================================
void term_fg(int color) {
    if (color >= 0 && color <= 9) {
        fputs(FG[color], stdout);
    }
}

void term_bg(int color) {
    if (color >= 0 && color <= 9) {
        fputs(BG[color], stdout);
    }
}

void term_reset(void) {
    fputs(ANSI_RESET, stdout);
}

void term_bold(int on) {
    fputs(on ? ANSI_BOLD : ANSI_DIM, stdout);
}

void term_reverse(int on) {
    fputs(on ? ANSI_REVERSE : ANSI_RESET, stdout);
}

// ============================================================================
// Box drawing
// ============================================================================
void term_box_tl(void) { fputs(BOX_TL, stdout); }
void term_box_tr(void) { fputs(BOX_TR, stdout); }
void term_box_bl(void) { fputs(BOX_BL, stdout); }
void term_box_br(void) { fputs(BOX_BR, stdout); }
void term_box_h(void)  { fputs(BOX_H, stdout); }
void term_box_v(void)  { fputs(BOX_V, stdout); }

// ============================================================================
// Output
// ============================================================================
void term_putc(const char* s) {
    if (s && s[0]) {
        putchar(s[0]);
    }
}

void term_puts(const char* s) {
    fputs(s, stdout);
}

void term_flush(void) {
    fflush(stdout);
}

// ============================================================================
// Input
// ============================================================================
int term_read_key(void) {
    unsigned char c;
    int n = read(STDIN_FILENO, &c, 1);
    
    if (n <= 0) return -1;
    
    // Escape sequence
    if (c == 27) {
        char seq[3];
        if (read(STDIN_FILENO, &seq[0], 1) != 1) return 27;
        if (read(STDIN_FILENO, &seq[1], 1) != 1) return 27;
        
        if (seq[0] == '[') {
            if (seq[1] >= '0' && seq[1] <= '9') {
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

// ============================================================================
// Terminal size
// ============================================================================
void term_size(int* w, int* h) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        if (w) *w = ws.ws_col;
        if (h) *h = ws.ws_row;
    } else {
        if (w) *w = 80;
        if (h) *h = 24;
    }
}

int term_width(void) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_col;
    }
    return 80;
}

int term_height(void) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_row;
    }
    return 24;
}

// ============================================================================
// Sleep
// ============================================================================
void term_sleep(int ms) {
    usleep(ms * 1000);
}

// ============================================================================
// Beep
// ============================================================================
void term_beep(void) {
    putchar('\007');
    fflush(stdout);
}

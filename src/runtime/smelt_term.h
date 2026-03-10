#ifndef SMELT_TERM_H
#define SMELT_TERM_H

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Raw Terminal I/O - ANSI Escape Codes Only
// NO business logic here - just raw terminal manipulation
// ============================================================================

// Terminal setup/teardown
void term_enter_raw(void);      // Enter raw mode, hide cursor
void term_exit_raw(void);       // Restore terminal, show cursor

// Cursor movement
void term_cursor_home(void);    // Move to 0,0
void term_cursor_goto(int x, int y);  // Move to x,y
void term_cursor_up(int n);
void term_cursor_down(int n);
void term_cursor_left(int n);
void term_cursor_right(int n);
void term_cursor_hide(void);
void term_cursor_show(void);

// Screen manipulation
void term_clear(void);          // Clear entire screen
void term_clear_line(void);     // Clear current line
void term_clear_eol(void);      // Clear to end of line

// Colors (0-7 standard, 9 default)
void term_fg(int color);        // Set foreground color
void term_bg(int color);        // Set background color
void term_reset(void);          // Reset all attributes
void term_bold(int on);         // Bold on/off
void term_reverse(int on);      // Reverse video on/off

// Box drawing (UTF-8)
void term_box_tl(void);  // Top-left corner
void term_box_tr(void);  // Top-right corner
void term_box_bl(void);  // Bottom-left corner
void term_box_br(void);  // Bottom-right corner
void term_box_h(void);   // Horizontal line
void term_box_v(void);   // Vertical line

// Output
void term_putc(const char* s);  // Takes string, uses first char
void term_puts(const char* s);
void term_flush(void);

// Input (blocking)
int term_read_key(void);  // Returns key code or -1

// Terminal size
void term_size(int* w, int* h);
int term_width(void);
int term_height(void);

// Sleep (milliseconds)
void term_sleep(int ms);

// Beep
void term_beep(void);

#ifdef __cplusplus
}
#endif

#endif // SMELT_TERM_H

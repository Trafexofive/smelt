module term

// ============================================================================
// Raw Terminal Bindings - C provides ONLY escape codes
// All logic is in Smelt
// ============================================================================

extern "smelt_term.h" {
    void term_enter_raw()
    void term_exit_raw()

    // Cursor
    void term_cursor_home()
    void term_cursor_goto(int x, int y)
    void term_cursor_up(int n)
    void term_cursor_down(int n)
    void term_cursor_left(int n)
    void term_cursor_right(int n)
    void term_cursor_hide()
    void term_cursor_show()

    // Screen
    void term_clear()
    void term_clear_line()
    void term_clear_eol()

    // Colors
    void term_fg(int color)
    void term_bg(int color)
    void term_reset()
    void term_bold(int on)
    void term_reverse(int on)

    // Box drawing
    void term_box_tl()
    void term_box_tr()
    void term_box_bl()
    void term_box_br()
    void term_box_h()
    void term_box_v()

    // Output
    void term_putc(str c)
    void term_puts(str s)
    void term_flush()

    // Input
    int term_read_key()

    // Terminal size - MVP returns fixed values
    // Full impl would need pointer support
    int term_width()
    int term_height()

    // Sleep
    void term_sleep(int ms)

    // Beep
    void term_beep()
}

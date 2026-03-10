module main

import term
import string

// ============================================================================
// Working TUI Demo - No fancy architecture, just code that COMPILES
// ============================================================================

// Draw a box at position
void draw_box(int x, int y, int w, int h, str title) {
    // Corners
    term.term_cursor_goto(x, y)
    term.term_box_tl()
    term.term_cursor_goto(x + w - 1, y)
    term.term_box_tr()
    term.term_cursor_goto(x, y + h - 1)
    term.term_box_bl()
    term.term_cursor_goto(x + w - 1, y + h - 1)
    term.term_box_br()
    
    // Horizontal lines
    i = 1
    while i < w - 1 {
        term.term_cursor_goto(x + i, y)
        term.term_box_h()
        term.term_cursor_goto(x + i, y + h - 1)
        term.term_box_h()
        i = i + 1
    }
    
    // Vertical lines
    i = 1
    while i < h - 1 {
        term.term_cursor_goto(x, y + i)
        term.term_box_v()
        term.term_cursor_goto(x + w - 1, y + i)
        term.term_box_v()
        i = i + 1
    }
    
    // Title
    if title != "" {
        tlen = string.len(title)
        tx = x + (w - tlen - 2) / 2
        term.term_cursor_goto(tx, y)
        term.term_puts(" " + title + " ")
    }
}

// Draw a label
void draw_label(int x, int y, str text, int color) {
    term.term_fg(color)
    term.term_cursor_goto(x, y)
    term.term_puts(text)
    term.term_reset()
}

// Draw a button
void draw_button(int x, int y, int w, str text, int pressed) {
    if pressed != 0 {
        term.term_fg(7)  // WHITE
        term.term_bg(4)  // BLUE
    } else {
        term.term_fg(0)  // BLACK
        term.term_bg(7)  // WHITE
    }
    
    // Background
    row = 0
    while row < 3 {
        term.term_cursor_goto(x, y + row)
        col = 0
        while col < w {
            term.term_putc(" ")
            col = col + 1
        }
        row = row + 1
    }
    
    // Text centered
    tlen = string.len(text)
    tx = x + (w - tlen) / 2
    term.term_cursor_goto(tx, y + 1)
    term.term_puts(text)
    
    term.term_reset()
}

int main() {
    print("TUI Demo - Actual Working Code")
    print("Ctrl+C or q/ESC to exit")
    
    term.term_enter_raw()
    term.term_cursor_hide()
    term.term_clear()
    
    tw = 80
    th = 24
    running = 1
    frame = 0
    btn_state = 0
    
    while running {
        term.term_clear()

        frame = frame + 1

        // Draw background panel
        draw_box(0, 0, tw, th - 1, "TUI Framework")

        // Draw main content box
        draw_box(2, 2, 76, 12, "Main Content")

        // Draw labels
        draw_label(5, 4, "Working TUI Demo", 3)  // YELLOW
        draw_label(5, 6, "No broken promises", 2)  // GREEN
        draw_label(5, 8, "Code that compiles", 5)  // MAGENTA

        // Draw button
        draw_button(30, 16, 20, "Click Me!", btn_state)

        // Draw status panel
        draw_box(2, 20, 76, 3, "Status")

        // Frame counter
        frame_str = "Frame: "
        if frame < 10 {
            frame_str = frame_str + "00"
        }
        if frame >= 10 {
            if frame < 100 {
                frame_str = frame_str + "0"
            }
        }
        draw_label(4, 21, frame_str, 7)

        term.term_flush()

        // Small delay for visibility
        term.term_sleep(50)

        // Input (non-blocking)
        key = term.term_read_key()

        if key == 113 {
            running = 0
        }
        if key == 27 {
            running = 0
        }
        btn_state = 0
        if key == 32 {
            btn_state = 1
        }
    }
    
    term.term_cursor_show()
    term.term_exit_raw()
    term.term_clear()
    
    print("Demo exited cleanly!")
    
    return 0
}

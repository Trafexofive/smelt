module main

import tui
import term
import string

// ============================================================================
// Smelt TUI Framework Demo
// ALL business logic in Smelt - C only provides raw terminal codes
// ============================================================================

int main() {
    // Enter raw terminal mode
    term.term_enter_raw()
    term.term_cursor_hide()
    term.term_clear()

    // Use fixed terminal size for MVP
    // (pointer params not yet supported)
    tw = 80
    th = 24
    
    running = 1
    
    while running {
        // Clear screen
        term.term_clear()
        
        // Draw main window
        term.term_cursor_goto(0, 0)
        term.term_fg(tui.CYAN)
        term.term_bg(tui.BLACK)
        
        // Top border
        i = 0
        while i < tw {
            term.term_cursor_goto(i, 0)
            if i == 0 {
                term.term_box_tl()
            } else if i == tw - 1 {
                term.term_box_tr()
            } else {
                term.term_box_h()
            }
            i = i + 1
        }
        
        // Bottom border
        i = 0
        while i < tw {
            term.term_cursor_goto(i, th - 1)
            if i == 0 {
                term.term_box_bl()
            } else if i == tw - 1 {
                term.term_box_br()
            } else {
                term.term_box_h()
            }
            i = i + 1
        }
        
        // Side borders
        i = 1
        while i < th - 1 {
            term.term_cursor_goto(0, i)
            term.term_box_v()
            term.term_cursor_goto(tw - 1, i)
            term.term_box_v()
            i = i + 1
        }
        
        // Title
        title = " Smelt TUI Framework Demo "
        title_x = (tw - string.len(title)) / 2
        term.term_cursor_goto(title_x, 0)
        term.term_puts(title)
        
        // Content
        term.term_reset()
        term.term_cursor_goto(2, 3)
        term.term_puts("Welcome to Smelt TUI Framework!")
        
        term.term_cursor_goto(2, 5)
        term.term_bold(1)
        term.term_puts("Framework Features:")
        term.term_bold(0)
        
        term.term_cursor_goto(4, 6)
        term.term_puts("- All logic in Smelt")
        
        term.term_cursor_goto(4, 7)
        term.term_puts("- C only provides escape codes")
        
        term.term_cursor_goto(4, 8)
        term.term_puts("- GC-managed instances")
        
        term.term_cursor_goto(4, 9)
        term.term_puts("- String operations")
        
        term.term_cursor_goto(4, 10)
        term.term_puts("- Window rendering")
        
        term.term_cursor_goto(4, 11)
        term.term_puts("- Color support")
        
        // Status bar
        term.term_cursor_goto(0, th - 1)
        term.term_reverse(1)
        status = " Press 'q' or ESC to quit | Smelt TUI Framework "
        term.term_puts(status)
        term.term_reset()
        
        term.term_flush()
        
        // Read input
        key = term.term_read_key()
        
        if key == 113 {  // 'q'
            running = 0
        }
        if key == 27 {  // ESC
            running = 0
        }
    }
    
    // Cleanup
    term.term_cursor_show()
    term.term_exit_raw()
    term.term_clear()
    
    print("TUI Demo exited cleanly")
    
    return 0
}

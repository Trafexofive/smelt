module main

import tui
import string

// ============================================================================
// Smelt TUI Demo Application
// Custom TUI engine with GC-managed instances
// ============================================================================

// Create a new panel
void* panel_new(str title, int x, int y, int w, int h) {
    win = tui.window_new(app, x, y, w, h)
    tui.window_title(win, title)
    return win
}

// Add content to panel
void panel_add_line(void* win, str line) {
    tui.window_print(win, line)
}

int main() {
    print("Starting Smelt TUI Demo...")
    print("Press 'q' or ESC to quit")

    // Initialize TUI
    app = tui.app_new()

    // Use fixed terminal size for MVP
    tw = 80
    th = 24

    // Create main window
    main_win = tui.window_new(app, 0, 0, tw, th)
    tui.window_title(main_win, "Smelt TUI Demo - Press 'q' to quit")
    tui.window_set_border(main_win, 1)
    tui.window_set_colors(main_win, tui.WHITE, tui.DEFAULT)

    // Create info panel
    info = panel_new("Info", 2, 2, 38, 10)
    tui.window_set_colors(info, tui.CYAN, tui.DEFAULT)
    panel_add_line(info, "Welcome to Smelt TUI!")
    panel_add_line(info, "")
    panel_add_line(info, "Features:")
    panel_add_line(info, "- GC-managed instances")
    panel_add_line(info, "- String operations")
    panel_add_line(info, "- Window rendering")
    panel_add_line(info, "- ANSI colors")

    // Create status panel
    status = panel_new("Status", 2, 14, 38, 8)
    tui.window_set_colors(status, tui.GREEN, tui.DEFAULT)
    panel_add_line(status, "System: OK")
    panel_add_line(status, "Memory: GC managed")
    panel_add_line(status, "Runtime: C + Smelt")
    panel_add_line(status, "TUI: Custom ANSI")

    // Create help panel
    help = panel_new("Help", tw - 42, 2, 40, 20)
    tui.window_set_colors(help, tui.YELLOW, tui.DEFAULT)
    panel_add_line(help, "Key bindings:")
    panel_add_line(help, "q / ESC  - Quit")
    panel_add_line(help, "")
    panel_add_line(help, "This demo shows:")
    panel_add_line(help, "- Multiple windows")
    panel_add_line(help, "- Borders & titles")
    panel_add_line(help, "- Text rendering")
    panel_add_line(help, "- Color support")
    panel_add_line(help, "- GC management")

    // Run main loop
    tui.app_run(app)

    // Cleanup
    tui.app_stop(app)
    tui.app_free(app)

    print("TUI Demo exited cleanly")
    return 0
}

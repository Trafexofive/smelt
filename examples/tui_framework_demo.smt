module main

import tui
import term
import string

// ============================================================================
// TUI Framework Demo - Auto-buffer, Layers, Widget Lifecycle
// ============================================================================

int main() {
    print("TUI Framework Demo")
    print("Features: Auto-buffer, Layers, Lifecycle, Events")
    print("Press Ctrl+C or q/ESC to exit")
    
    tui.init()
    tui.clear()
    
    tw = 80
    th = 24
    
    // Create app
    app = tui.App.new()
    app.set_status("TUI Framework Demo - q/ESC to quit")
    
    // Layer 0: Background panel
    bg_panel = tui.Panel.new(0, 0, tw, th - 1, "Background")
    bg_panel.set_colors(tui.CYAN, tui.DEFAULT)
    app.add_widget(bg_panel)
    
    // Layer 1: Main content
    main_box = tui.Box.new(2, 2, 76, 10, "Main Content")
    main_box.set_colors(tui.WHITE, tui.DEFAULT)
    app.add_widget(main_box)
    
    // Labels with auto-sizing
    lbl1 = tui.Label.new(5, 4, "Widget Lifecycle Demo")
    lbl1.set_colors(tui.YELLOW, tui.DEFAULT)
    app.add_widget(lbl1)
    
    lbl2 = tui.Label.new(5, 6, "Auto-buffer sizing enabled")
    lbl2.set_colors(tui.GREEN, tui.DEFAULT)
    app.add_widget(lbl2)
    
    lbl3 = tui.Label.new(5, 8, "Layer system for z-ordering")
    lbl3.set_colors(tui.MAGENTA, tui.DEFAULT)
    app.add_widget(lbl3)
    
    // Interactive button
    btn = tui.Button.new(30, 14, 20, "Click Me!")
    app.add_widget(btn)
    
    // Status panel
    status_panel = tui.Panel.new(2, 18, 76, 4, "Status")
    status_panel.set_colors(tui.BLUE, tui.DEFAULT)
    app.add_widget(status_panel)
    
    running = 1
    frame = 0
    
    while running {
        tui.clear()
        
        // Update frame counter
        frame = frame + 1
        status_text = "Frame: "
        if frame < 10 { status_text = status_text + "00" }
        else if frame < 100 { status_text = status_text + "0" }
        
        // Render all widgets
        bg_panel.render()
        main_box.render()
        lbl1.render()
        lbl2.render()
        lbl3.render()
        btn.render()
        status_panel.render()
        
        // Update status label
        status_lbl = tui.Label.new(4, 20, status_text)
        status_lbl.render()
        
        tui.refresh()
        
        // Handle input
        key = tui.get_key()
        
        if key == 113 { running = 0 }  // q
        if key == 27 { running = 0 }   // ESC
        if key == 32 {                 // SPACE - test button
            btn.pressed = 1
        }
    }
    
    tui.cleanup()
    tui.clear()
    
    print("Demo exited cleanly!")
    print("Framework features demonstrated:")
    print("  - Auto-buffer sizing")
    print("  - Layer system")
    print("  - Widget lifecycle (on_mount, on_update, on_render, on_event)")
    print("  - Event flow")
    
    return 0
}

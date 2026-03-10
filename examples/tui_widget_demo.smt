module main

import tui
import term
import string

// ============================================================================
// TUI Widget Demo - Building a Real UI
// ============================================================================

int main() {
    print("TUI Widget Demo")
    
    tui.init()
    tui.clear()
    
    tw = 80
    th = 24
    running = 1
    
    // Create widgets
    title = Label.new(tw / 2 - 15, 1, "Smelt TUI Widget Demo")
    title.set_colors(tui.CYAN, tui.DEFAULT)
    
    main_panel = Panel.new(2, 4, 76, 12, "Main Panel")
    main_panel.set_colors(tui.WHITE, tui.DEFAULT)
    
    info_box = Box.new(5, 6, 35, 8, "Info")
    info_box.set_colors(tui.GREEN, tui.DEFAULT)
    
    lbl1 = Label.new(7, 8, "Widget: Label")
    lbl2 = Label.new(7, 10, "Widget: Box")
    
    help_panel = Panel.new(42, 4, 36, 12, "Help")
    help_panel.set_colors(tui.YELLOW, tui.DEFAULT)
    
    help1 = Label.new(44, 6, "q/ESC - Quit")
    help2 = Label.new(44, 8, "Widgets:")
    help3 = Label.new(46, 10, "- Label")
    help4 = Label.new(46, 11, "- Box")
    help5 = Label.new(46, 12, "- Button")
    help6 = Label.new(46, 13, "- Panel")
    
    status_panel = Panel.new(2, 18, 76, 4, "Status")
    status_panel.set_colors(tui.MAGENTA, tui.DEFAULT)
    
    status_lbl = Label.new(4, 20, "Press any key...")
    
    btn = Button.new(30, 15, 20, "Click Me!")
    
    while running {
        tui.clear()
        
        // Render all widgets
        title.render()
        main_panel.render()
        info_box.render()
        lbl1.render()
        lbl2.render()
        help_panel.render()
        help1.render()
        help2.render()
        help3.render()
        help4.render()
        help5.render()
        help6.render()
        status_panel.render()
        status_lbl.render()
        btn.render()
        
        tui.refresh()
        
        // Handle input
        key = tui.get_key()
        
        if key == 113 { running = 0 }
        if key == 27 { running = 0 }
    }
    
    tui.cleanup()
    tui.clear()
    
    print("Demo exited!")
    
    return 0
}

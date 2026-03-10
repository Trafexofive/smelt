module tui

import term
import string

// ============================================================================
// TUI Framework - Simplified for Current Compiler
// Auto-buffer, basic widget system
// ============================================================================

// Constants
const BLACK = 0
const RED = 1
const GREEN = 2
const YELLOW = 3
const BLUE = 4
const MAGENTA = 5
const CYAN = 6
const WHITE = 7
const DEFAULT = 9

const KEY_UP = 259
const KEY_DOWN = 258
const KEY_LEFT = 260
const KEY_RIGHT = 261
const KEY_ENTER = 10
const KEY_ESCAPE = 27
const KEY_BACKSPACE = 127
const KEY_SPACE = 32

// ----------------------------------------------------------------------------
// AutoBuffer - Dynamic text buffer
// ----------------------------------------------------------------------------
instance AutoBuffer {
    str content
    int width
    int height
    
    AutoBuffer.new() {
        self.content = ""
        self.width = 0
        self.height = 0
    }
    
    void clear(AutoBuffer self) {
        self.content = ""
        self.width = 0
        self.height = 0
    }
    
    void append(AutoBuffer self, str line) {
        if self.content != "" {
            self.content = self.content + "\n" + line
        } else {
            self.content = line
        }
        
        // Auto-size
        line_len = string.len(line)
        if line_len > self.width {
            self.width = line_len
        }
        self.height = self.height + 1
    }
    
    void render_at(AutoBuffer self, int ox, int oy, int max_w, int max_h) {
        line_idx = 0
        start = 0
        len = string.len(self.content)

        while line_idx < max_h {
            if start >= len { break }
            // Find end of line
            end = start
            while end < len {
                c = string.char_at(self.content, end)
                if c == "\n" { break }
                end = end + 1
            }
            
            // Extract and render
            line = string.substr(self.content, start, end - start)
            
            term.term_cursor_goto(ox, oy + line_idx)
            term.term_puts(line)
            
            // Clear rest
            pad = max_w - string.len(line)
            i = 0
            while i < pad {
                term.term_putc(" ")
                i = i + 1
            }
            
            // Next line
            if string.char_at(self.content, end) == "\n" {
                start = end + 1
            } else {
                break
            }
            line_idx = line_idx + 1
        }
    }
}

// ----------------------------------------------------------------------------
// Widget - Base with lifecycle hooks
// ----------------------------------------------------------------------------
instance Widget {
    int x, y, w, h
    str id
    str text
    int fg, bg
    int visible
    AutoBuffer buffer
    
    Widget.new(int x, int y, int w, int h, str id) {
        self.x = x
        self.y = y
        self.w = w
        self.h = h
        self.id = id
        self.text = ""
        self.fg = WHITE
        self.bg = DEFAULT
        self.visible = 1
        self.buffer = AutoBuffer.new()
    }
    
    // Lifecycle hooks - override in subclasses
    void on_mount(Widget self) {
        // Called when added
    }
    
    void on_update(Widget self) {
        // Called every frame
    }
    
    void on_render(Widget self) {
        // Called to render
    }
    
    int on_key(Widget self, int key) {
        return 0  // Not handled
    }
    
    // Public API
    void set_pos(Widget self, int x, int y) {
        self.x = x
        self.y = y
    }
    
    void set_size(Widget self, int w, int h) {
        self.w = w
        self.h = h
    }
    
    void set_text(Widget self, str text) {
        self.text = text
    }
    
    void set_colors(Widget self, int fg, int bg) {
        self.fg = fg
        self.bg = bg
    }
    
    void show(Widget self) {
        self.visible = 1
    }
    
    void hide(Widget self) {
        self.visible = 0
    }
    
    // Internal render
    void render(Widget self) {
        if self.visible == 0 { return }
        
        self.on_update()
        self.on_render()
    }
}

// ----------------------------------------------------------------------------
// Label
// ----------------------------------------------------------------------------
instance Label {
    Widget base
    
    Label.new(int x, int y, str text) {
        self.base = Widget.new(x, y, string.len(text), 1, "label")
        self.base.text = text
    }
    
    void on_render(Label self) {
        term.term_fg(self.base.fg)
        term.term_bg(self.base.bg)
        term.term_cursor_goto(self.base.x, self.base.y)
        term.term_puts(self.base.text)
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// Box - Container with border
// ----------------------------------------------------------------------------
instance Box {
    Widget base
    str title
    
    Box.new(int x, int y, int w, int h, str title) {
        self.base = Widget.new(x, y, w, h, "box")
        self.title = title
    }
    
    void set_title(Box self, str title) {
        self.title = title
    }
    
    void on_render(Box self) {
        x = self.base.x
        y = self.base.y
        w = self.base.w
        h = self.base.h
        
        term.term_fg(self.base.fg)
        term.term_bg(self.base.bg)
        
        // Corners
        term.term_cursor_goto(x, y)
        term.term_box_tl()
        term.term_cursor_goto(x + w - 1, y)
        term.term_box_tr()
        term.term_cursor_goto(x, y + h - 1)
        term.term_box_bl()
        term.term_cursor_goto(x + w - 1, y + h - 1)
        term.term_box_br()
        
        // Horizontal
        i = 1
        while i < w - 1 {
            term.term_cursor_goto(x + i, y)
            term.term_box_h()
            term.term_cursor_goto(x + i, y + h - 1)
            term.term_box_h()
            i = i + 1
        }
        
        // Vertical
        i = 1
        while i < h - 1 {
            term.term_cursor_goto(x, y + i)
            term.term_box_v()
            term.term_cursor_goto(x + w - 1, y + i)
            term.term_box_v()
            i = i + 1
        }
        
        // Title
        if self.title != "" {
            tlen = string.len(self.title)
            tx = x + (w - tlen - 2) / 2
            term.term_cursor_goto(tx, y)
            term.term_puts(" " + self.title + " ")
        }
        
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// Button
// ----------------------------------------------------------------------------
instance Button {
    Widget base
    int pressed
    
    Button.new(int x, int y, int w, str text) {
        self.base = Widget.new(x, y, w, 3, "button")
        self.base.text = text
        self.base.fg = BLACK
        self.base.bg = WHITE
        self.pressed = 0
    }
    
    int on_key(Button self, int key) {
        if key == KEY_ENTER {
            self.pressed = 1
            return 1
        }
        if key == KEY_SPACE {
            self.pressed = 1
            return 1
        }
        return 0
    }
    
    void on_render(Button self) {
        x = self.base.x
        y = self.base.y
        w = self.base.w
        
        if self.pressed != 0 {
            term.term_fg(WHITE)
            term.term_bg(BLUE)
        } else {
            term.term_fg(self.base.fg)
            term.term_bg(self.base.bg)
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
        
        // Text
        tlen = string.len(self.base.text)
        tx = x + (w - tlen) / 2
        term.term_cursor_goto(tx, y + 1)
        term.term_puts(self.base.text)
        
        term.term_reset()
        self.pressed = 0
    }
}

// ----------------------------------------------------------------------------
// Panel
// ----------------------------------------------------------------------------
instance Panel {
    Widget base
    str title
    
    Panel.new(int x, int y, int w, int h, str title) {
        self.base = Widget.new(x, y, w, h, "panel")
        self.title = title
    }
    
    void on_render(Panel self) {
        x = self.base.x
        y = self.base.y
        w = self.base.w
        h = self.base.h
        
        term.term_fg(self.base.fg)
        term.term_bg(self.base.bg)
        
        // Border
        term.term_cursor_goto(x, y)
        term.term_box_tl()
        term.term_cursor_goto(x + w - 1, y)
        term.term_box_tr()
        term.term_cursor_goto(x, y + h - 1)
        term.term_box_bl()
        term.term_cursor_goto(x + w - 1, y + h - 1)
        term.term_box_br()
        
        i = 1
        while i < w - 1 {
            term.term_cursor_goto(x + i, y)
            term.term_box_h()
            term.term_cursor_goto(x + i, y + h - 1)
            term.term_box_h()
            i = i + 1
        }
        
        i = 1
        while i < h - 1 {
            term.term_cursor_goto(x, y + i)
            term.term_box_v()
            term.term_cursor_goto(x + w - 1, y + i)
            term.term_box_v()
            i = i + 1
        }
        
        // Title
        if self.title != "" {
            tlen = string.len(self.title)
            tx = x + (w - tlen - 2) / 2
            term.term_cursor_goto(tx, y)
            term.term_puts(" " + self.title + " ")
        }
        
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------

void clear() { term.term_clear() }
void refresh() { term.term_flush() }
int get_key() { return term.term_read_key() }
void os_sleep(int ms) { term.term_sleep(ms) }
void init() { term.term_enter_raw(); term.term_cursor_hide() }
void cleanup() { term.term_cursor_show(); term.term_exit_raw() }

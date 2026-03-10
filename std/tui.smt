module tui

import term
import string

// ============================================================================
// Smelt TUI Framework - ALL logic in Smelt
// C only provides raw terminal escape codes
// ============================================================================

// ----------------------------------------------------------------------------
// Color Constants
// ----------------------------------------------------------------------------
const BLACK = 0
const RED = 1
const GREEN = 2
const YELLOW = 3
const BLUE = 4
const MAGENTA = 5
const CYAN = 6
const WHITE = 7
const DEFAULT = 9

// ----------------------------------------------------------------------------
// Key Constants
// ----------------------------------------------------------------------------
const KEY_UP = 259
const KEY_DOWN = 258
const KEY_LEFT = 260
const KEY_RIGHT = 261
const KEY_ENTER = 10
const KEY_ESCAPE = 27
const KEY_BACKSPACE = 127
const KEY_TAB = 9
const KEY_DELETE = 127
const KEY_HOME = 339
const KEY_END = 340
const KEY_PAGE_UP = 337
const KEY_PAGE_DOWN = 338

// ----------------------------------------------------------------------------
// Rect - Rectangle for layout
// ----------------------------------------------------------------------------
instance Rect {
    int x
    int y
    int w
    int h
    
    // Create rect
    Rect new(int x, int y, int w, int h) {
        self.x = x
        self.y = y
        self.w = w
        self.h = h
    }
    
    // Check if point is inside
    int contains(Rect self, int px, int py) {
        if px < self.x { return 0 }
        if px >= self.x + self.w { return 0 }
        if py < self.y { return 0 }
        if py >= self.y + self.h { return 0 }
        return 1
    }
    
    // Shrink rect (for borders)
    Rect shrink(Rect self, int amount) {
        return Rect.new(self.x + amount, self.y + amount, self.w - amount * 2, self.h - amount * 2)
    }
}

// ----------------------------------------------------------------------------
// Color - Foreground/Background pair
// ----------------------------------------------------------------------------
instance Color {
    int fg
    int bg
    
    Color new(int fg, int bg) {
        self.fg = fg
        self.bg = bg
    }
    
    // Apply color to terminal
    void apply(Color self) {
        term.term_fg(self.fg)
        term.term_bg(self.bg)
    }
    
    // Default color scheme
    Color default_colors() {
        return Color.new(WHITE, BLACK)
    }
}

// ----------------------------------------------------------------------------
// Buffer - Text buffer with lines (GC-managed)
// ----------------------------------------------------------------------------
instance Buffer {
    str content
    int line_count
    
    Buffer new() {
        self.content = ""
        self.line_count = 0
    }
    
    // Clear buffer
    void clear(Buffer self) {
        self.content = ""
        self.line_count = 0
    }
    
    // Append line
    void append(Buffer self, str line) {
        if self.content != "" {
            self.content = self.content + "\n" + line
        } else {
            self.content = line
        }
        self.line_count = self.line_count + 1
    }
    
    // Get line at index
    str get_line(Buffer self, int index) {
        if index < 0 { return "" }
        if index >= self.line_count { return "" }

        // Simple line extraction (MVP)
        i = 0
        start = 0
        len = string.len(self.content)

        while i < len {
            if i >= index { break }
            c = string.char_at(self.content, i)
            if c == "\n" {
                start = i + 1
                i = i + 1
            } else {
                i = i + 1
            }
        }
        
        // Find end of line
        end = start
        while end < len {
            c = string.char_at(self.content, end)
            if c == "\n" { break }
            if c == "" { break }
            end = end + 1
        }

        return string.substr(self.content, start, end - start)
    }

    // Render buffer to screen at position
    void render_at(Buffer self, int x, int y, int max_w, int max_h) {
        i = 0
        start = 0
        len = string.len(self.content)
        row = 0

        while row < max_h {
            if start >= len { break }
            // Find end of line
            end = start
            while end < len {
                c = string.char_at(self.content, end)
                if c == "\n" {
                    break
                }
                end = end + 1
            }
            
            // Extract and render line
            line = string.substr(self.content, start, end - start)
            
            // Truncate to max width
            if string.len(line) > max_w {
                line = string.left(line, max_w)
            }
            
            // Move cursor and print
            term.term_cursor_goto(x, y + row)
            term.term_puts(line)
            
            // Clear rest of line
            pad = max_w - string.len(line)
            j = 0
            while j < pad {
                term.term_putc(" ")
                j = j + 1
            }
            
            // Next line
            if string.char_at(self.content, end) == "\n" {
                start = end + 1
            } else {
                break
            }
            row = row + 1
        }
        
        // Clear remaining rows
        while row < max_h {
            term.term_cursor_goto(x, y + row)
            j = 0
            while j < max_w {
                term.term_putc(" ")
                j = j + 1
            }
            row = row + 1
        }
    }
}

// ----------------------------------------------------------------------------
// Window - A renderable window with border, title, content
// ----------------------------------------------------------------------------
instance Window {
    Rect rect
    Color colors
    Buffer buffer
    str title
    int has_border
    int visible
    
    // Create new window
    Window new(int x, int y, int w, int h) {
        self.rect = Rect.new(x, y, w, h)
        self.colors = Color.new(WHITE, BLACK)
        self.buffer = Buffer.new()
        self.title = ""
        self.has_border = 1
        self.visible = 1
    }
    
    // Set title
    void set_title(Window self, str title) {
        self.title = title
    }
    
    // Set colors
    void set_colors(Window self, int fg, int bg) {
        self.colors = Color.new(fg, bg)
    }
    
    // Set border
    void set_border(Window self, int enabled) {
        self.has_border = enabled
    }
    
    // Clear content
    void clear(Window self) {
        self.buffer.clear()
    }
    
    // Print text
    void print(Window self, str text) {
        self.buffer.append(text)
    }
    
    // Draw border
    void draw_border(Window self) {
        if self.has_border == 0 {
            return
        }
        
        r = self.rect
        self.colors.apply()
        
        // Corners
        term.term_cursor_goto(r.x, r.y)
        term.term_box_tl()
        
        term.term_cursor_goto(r.x + r.w - 1, r.y)
        term.term_box_tr()
        
        term.term_cursor_goto(r.x, r.y + r.h - 1)
        term.term_box_bl()
        
        term.term_cursor_goto(r.x + r.w - 1, r.y + r.h - 1)
        term.term_box_br()
        
        // Horizontal lines
        i = 1
        while i < r.w - 1 {
            term.term_cursor_goto(r.x + i, r.y)
            term.term_box_h()
            term.term_cursor_goto(r.x + i, r.y + r.h - 1)
            term.term_box_h()
            i = i + 1
        }
        
        // Vertical lines
        i = 1
        while i < r.h - 1 {
            term.term_cursor_goto(r.x, r.y + i)
            term.term_box_v()
            term.term_cursor_goto(r.x + r.w - 1, r.y + i)
            term.term_box_v()
            i = i + 1
        }
        
        // Title
        if self.title != "" {
            title_len = string.len(self.title)
            title_x = r.x + (r.w - title_len - 2) / 2
            term.term_cursor_goto(title_x, r.y)
            term.term_puts(" " + self.title + " ")
        }
        
        term.term_reset()
    }
    
    // Render window (border + content)
    void render(Window self) {
        if self.visible == 0 {
            return
        }
        
        self.draw_border()
        
        // Calculate content area
        if self.has_border {
            inner = self.rect.shrink(1)
        } else {
            inner = self.rect
        }
        
        // Render buffer content
        self.buffer.render_at(inner.x, inner.y, inner.w, inner.h)
    }
}

// ----------------------------------------------------------------------------
// App - TUI Application with window management
// ----------------------------------------------------------------------------
instance App {
    Window[] windows
    int focused
    int running
    str status
    int last_key
    int term_w
    int term_h
    
    // Create new app
    App new() {
        self.windows = null  // Will be initialized
        self.focused = 0
        self.running = 1
        self.status = ""
        self.last_key = 0
        self.term_w = term.term_width()
        self.term_h = term.term_height()
    }
    
    // Add window
    void add_window(App self, Window win) {
        // MVP: just track first window
        // Full impl would use dynamic array
        self.focused = 0
    }
    
    // Create and add window
    Window create_window(App self, int x, int y, int w, int h) {
        win = Window.new(x, y, w, h)
        self.add_window(win)
        return win
    }
    
    // Set status bar text
    void set_status(App self, str text) {
        self.status = text
    }
    
    // Handle input
    void handle_input(App self) {
        key = term.term_read_key()
        self.last_key = key

        if key == KEY_ESCAPE { self.running = 0 }
        if key == 113 { self.running = 0 }  // 'q'
    }
    
    // Render all windows
    void render(App self) {
        term.term_clear()
        
        // Render each window
        i = 0
        while i < 10 {  // MVP limit
            // Would iterate through windows array
            i = i + 1
        }
        
        // Draw status bar
        if self.status != "" {
            term.term_cursor_goto(0, self.term_h - 1)
            term.term_reverse(1)
            term.term_puts(self.status)
            term.term_reset()
        }
        
        term.term_flush()
    }
    
    // Run main loop
    void run(App self) {
        term.term_enter_raw()
        term.term_cursor_hide()
        term.term_clear()
        
        while self.running {
            self.render()
            self.handle_input()
        }
        
        term.term_cursor_show()
        term.term_exit_raw()
    }
    
    // Stop app
    void stop(App self) {
        self.running = 0
    }
}

// ----------------------------------------------------------------------------
// High-Level API
// ----------------------------------------------------------------------------

// Initialize and run TUI app
void run_app(str title) {
    app = App.new()
    app.set_status(title)
    app.run()
}

// Draw a simple box
void draw_box(int x, int y, int w, int h, str title, int fg, int bg) {
    win = Window.new(x, y, w, h)
    win.set_title(title)
    win.set_colors(fg, bg)
    win.render()
}

// Print text at position
void print_at(int x, int y, str text) {
    term.term_cursor_goto(x, y)
    term.term_puts(text)
}

// Clear screen
void clear() {
    term.term_clear()
}

// Refresh screen
void refresh() {
    term.term_flush()
}

// Get key
int get_key() {
    return term.term_read_key()
}

// Sleep
void sleep(int ms) {
    term.term_sleep(ms)
}

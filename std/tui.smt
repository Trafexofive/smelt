module tui

import string

// TUI (Terminal User Interface) library for Smelt
// Provides basic terminal drawing primitives

// ANSI escape codes for terminal control
const ESC = "\x1b["
const RESET = "\x1b[0m"

// Colors
const BLACK = "\x1b[30m"
const RED = "\x1b[31m"
const GREEN = "\x1b[32m"
const YELLOW = "\x1b[33m"
const BLUE = "\x1b[34m"
const MAGENTA = "\x1b[35m"
const CYAN = "\x1b[36m"
const WHITE = "\x1b[37m"

// Background colors
const BG_BLACK = "\x1b[40m"
const BG_RED = "\x1b[41m"
const BG_GREEN = "\x1b[42m"
const BG_YELLOW = "\x1b[43m"
const BG_BLUE = "\x1b[44m"
const BG_MAGENTA = "\x1b[45m"
const BG_CYAN = "\x1b[46m"
const BG_WHITE = "\x1b[47m"

// Text styles
const BOLD = "\x1b[1m"
const DIM = "\x1b[2m"
const ITALIC = "\x1b[3m"
const UNDERLINE = "\x1b[4m"
const BLINK = "\x1b[5m"
const REVERSE = "\x1b[7m"
const HIDDEN = "\x1b[8m"
const STRIKETHROUGH = "\x1b[9m"

// Cursor control
instance Cursor {
    Cursor home() {
        print("\x1b[H")
        return self
    }
    
    Cursor move(self, int row, int col) {
        print("\x1b[" + format_int(row) + ";" + format_int(col) + "H")
        return self
    }
    
    Cursor up(self, int n) {
        print("\x1b[" + format_int(n) + "A")
        return self
    }
    
    Cursor down(self, int n) {
        print("\x1b[" + format_int(n) + "B")
        return self
    }
    
    Cursor right(self, int n) {
        print("\x1b[" + format_int(n) + "C")
        return self
    }
    
    Cursor left(self, int n) {
        print("\x1b[" + format_int(n) + "D")
        return self
    }
    
    Cursor hide(self) {
        print("\x1b[?25l")
        return self
    }
    
    Cursor show(self) {
        print("\x1b[?25h")
        return self
    }
}

// Screen/terminal utilities
instance Screen {
    Screen clear() {
        print("\x1b[2J")
        return self
    }
    
    Screen clear_line() {
        print("\x1b[2K")
        return self
    }
    
    Screen clear_to_eol() {
        print("\x1b[K")
        return self
    }
    
    int width(self) {
        // TODO: query terminal
        return 80
    }
    
    int height(self) {
        // TODO: query terminal
        return 24
    }
}

// Box drawing characters
const BOX_SINGLE = "┌┐└┘─│├┤┬┴┼"
const BOX_DOUBLE = "╔╗╚╝═║╠╣╦╩╬"
const BOX_ROUND = "╭╮╰╯─│├┤┬┴┼"

// Simple box/panel for TUI layouts
instance Panel {
    int x
    int y
    int width
    int height
    str title
    str border_style
    
    Panel new(int x, int y, int w, int h) {
        self.x = x
        self.y = y
        self.width = w
        self.height = h
        self.title = ""
        self.border_style = BOX_SINGLE
    }
    
    Panel with_title(self, str title) {
        self.title = title
        return self
    }
    
    Panel with_border(self, str style) {
        self.border_style = style
        return self
    }
    
    void draw(self) {
        tl = self.border_style[0]  // top-left
        tr = self.border_style[1]  // top-right
        bl = self.border_style[2]  // bottom-left
        br = self.border_style[3]  // bottom-right
        h = self.border_style[4]   // horizontal
        v = self.border_style[5]   // vertical
        
        // Draw top border
        Cursor.move(self.x, self.y)
        print(tl)
        print(repeat(h, self.width - 2))
        print(tr)
        
        // Draw title if present
        if self.title != "" {
            title_pos = (self.width - 2 - string.len(self.title)) / 2
            Cursor.move(self.x + 1, self.y + title_pos + 1)
            print(" " + self.title + " ")
        }
        
        // Draw middle rows
        row = 1
        while row < self.height - 1 {
            Cursor.move(self.x + row, self.y)
            print(v)
            print(repeat(" ", self.width - 2))
            print(v)
            row++
        }
        
        // Draw bottom border
        Cursor.move(self.x + self.height - 1, self.y)
        print(bl)
        print(repeat(h, self.width - 2))
        print(br)
    }
    
    void draw_border(self) {
        self.draw()
    }
    
    void fill(self, str content) {
        row = 1
        while row < self.height - 1 {
            Cursor.move(self.x + row, self.y + 1)
            print(string.pad_right(string.left(content, self.width - 2), self.width - 2, " "))
            row++
        }
    }
    
    void print_at(self, int row, int col, str text) {
        Cursor.move(self.x + row, self.y + col)
        print(text)
    }
    
    void print_centered(self, int row, str text) {
        col = (self.width - 2 - string.len(text)) / 2
        self.print_at(row, col, text)
    }
}

// Progress bar widget
instance ProgressBar {
    int width
    int current
    int max
    str fill_char
    str empty_char
    
    ProgressBar new(int width, int max_val) {
        self.width = width
        self.current = 0
        self.max = max_val
        self.fill_char = "█"
        self.empty_char = "░"
    }
    
    ProgressBar with_chars(self, str fill, str empty) {
        self.fill_char = fill
        self.empty_char = empty
        return self
    }
    
    void set(self, int value) {
        self.current = value
        if self.current > self.max { self.current = self.max }
        if self.current < 0 { self.current = 0 }
    }
    
    void increment(self, int delta) {
        self.set(self.current + delta)
    }
    
    void draw(self) {
        filled = (self.current * self.width) / self.max
        empty = self.width - filled
        
        print("[")
        print(string.repeat(self.fill_char, filled))
        print(string.repeat(self.empty_char, empty))
        print("]")
        
        // Show percentage
        pct = (self.current * 100) / self.max
        print(" " + format_int(pct) + "%")
    }
}

// Button widget
instance Button {
    str label
    int width
    bool focused
    bool clicked
    
    Button new(str label) {
        self.label = label
        self.width = string.len(label) + 4
        self.focused = false
        self.clicked = false
    }
    
    Button with_width(self, int w) {
        self.width = w
        return self
    }
    
    void set_focused(self, bool f) {
        self.focused = f
    }
    
    void draw(self) {
        if self.focused {
            print(BOLD)
            print("[ ")
            print(self.label)
            print(" ]")
            print(RESET)
        } else {
            print("  ")
            print(self.label)
            print("  ")
        }
    }
    
    bool handle_key(self, int key) {
        if key == 13 or key == 32 {  // Enter or Space
            self.clicked = true
            return true
        }
        return false
    }
}

// Label widget
instance Label {
    str text
    int width
    str alignment  // "left", "center", "right"
    
    Label new(str text) {
        self.text = text
        self.width = string.len(text)
        self.alignment = "left"
    }
    
    Label with_alignment(self, str align) {
        self.alignment = align
        return self
    }
    
    Label with_width(self, int w) {
        self.width = w
        return self
    }
    
    void set_text(self, str t) {
        self.text = t
        self.width = string.len(t)
    }
    
    void draw(self) {
        if self.alignment == "center" {
            print(string.center(self.text, self.width, " "))
        } else if self.alignment == "right" {
            print(string.pad_left(self.text, self.width, " "))
        } else {
            print(string.pad_right(self.text, self.width, " "))
        }
    }
}

// Simple menu widget
instance Menu {
    str[] items
    int selected
    int width
    
    Menu new() {
        self.items = null  // Will be initialized with actual array when arrays are supported
        self.selected = 0
        self.width = 20
    }
    
    Menu with_items(self, str[] items) {
        self.items = items
        return self
    }
    
    Menu with_width(self, int w) {
        self.width = w
        return self
    }
    
    void select(self, int idx) {
        self.selected = idx
    }
    
    void select_next(self) {
        self.selected++
        // TODO: wrap around when array length is available
    }
    
    void select_prev(self) {
        self.selected--
        if self.selected < 0 { self.selected = 0 }
    }
    
    int selected_index(self) {
        return self.selected
    }
    
    str selected_item(self) {
        // TODO: return self.items[self.selected]
        return ""
    }
    
    void draw(self) {
        i = 0
        // TODO: iterate through items array
        while i < 5 {  // Placeholder
            if i == self.selected {
                print("> ")
                print(self.items[i])
            } else {
                print("  ")
                // TODO: print(self.items[i])
            }
            i++
        }
    }
}

// Input field widget
instance InputField {
    str value
    int max_length
    bool masked
    str mask_char
    int cursor_pos
    
    InputField new(int max_len) {
        self.value = ""
        self.max_length = max_len
        self.masked = false
        self.mask_char = "•"
        self.cursor_pos = 0
    }
    
    InputField masked(self, bool m) {
        self.masked = m
        return self
    }
    
    InputField with_mask_char(self, str c) {
        self.mask_char = c
        return self
    }
    
    str get_value(self) {
        return self.value
    }
    
    void set_value(self, str v) {
        if string.len(v) <= self.max_length {
            self.value = v
        }
    }
    
    void handle_key(self, int key) {
        // Backspace
        if key == 127 or key == 8 {
            if string.len(self.value) > 0 {
                self.value = string.substr(self.value, 0, string.len(self.value) - 1)
            }
        }
        // Regular character
        else if key >= 32 and key < 127 {
            if string.len(self.value) < self.max_length {
                char_str = "" + string.format_int(key)  // TODO: proper char conversion
                self.value = self.value + char_str
            }
        }
    }
    
    void draw(self) {
        print("[")
        if self.masked {
            print(string.repeat(self.mask_char, string.len(self.value)))
        } else {
            print(self.value)
        }
        print("]")
    }
}

// Helper function to create a simple TUI app layout
void run_tui_app(fn init, fn draw, fn handle_input, fn cleanup) {
    // Initialize
    init()
    
    // Main loop
    running = true
    while running {
        Screen.clear()
        Cursor.home()
        
        // Draw frame
        draw()
        
        // Handle input (simplified - would need actual key reading)
        // key = read_key()
        // running = handle_input(key)
    }
    
    // Cleanup
    cleanup()
}

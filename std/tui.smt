module tui

import term
import string

// ============================================================================
// Smelt TUI Framework - Real Widgets for Building UIs
// All logic in Smelt, C only provides raw terminal codes
// ============================================================================

// ----------------------------------------------------------------------------
// Constants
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

const KEY_UP = 259
const KEY_DOWN = 258
const KEY_LEFT = 260
const KEY_RIGHT = 261
const KEY_ENTER = 10
const KEY_ESCAPE = 27
const KEY_BACKSPACE = 127
const KEY_SPACE = 32

// ----------------------------------------------------------------------------
// Label - Displays text
// ----------------------------------------------------------------------------
instance Label {
    int x
    int y
    int w
    int h
    str text
    int fg
    int bg
    int visible

    Label new(int x, int y, str text) {
        self.x = x
        self.y = y
        self.w = string.len(text)
        self.h = 1
        self.text = text
        self.fg = WHITE
        self.bg = DEFAULT
        self.visible = 1
    }
    
    void set_text(Label self, str text) {
        self.text = text
        self.w = string.len(text)
    }
    
    void set_colors(Label self, int fg, int bg) {
        self.fg = fg
        self.bg = bg
    }
    
    void render(Label self) {
        if self.visible == 0 { return }
        term.term_fg(self.fg)
        term.term_bg(self.bg)
        term.term_cursor_goto(self.x, self.y)
        term.term_puts(self.text)
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// Box - A bordered container with title
// ----------------------------------------------------------------------------
instance Box {
    int x
    int y
    int w
    int h
    str title
    int fg
    int bg
    int visible

    Box new(int x, int y, int w, int h, str title) {
        self.x = x
        self.y = y
        self.w = w
        self.h = h
        self.title = title
        self.fg = WHITE
        self.bg = DEFAULT
        self.visible = 1
    }
    
    void set_title(Box self, str title) {
        self.title = title
    }
    
    void set_colors(Box self, int fg, int bg) {
        self.fg = fg
        self.bg = bg
    }
    
    void render(Box self) {
        if self.visible == 0 { return }
        
        term.term_fg(self.fg)
        term.term_bg(self.bg)
        
        // Corners
        term.term_cursor_goto(self.x, self.y)
        term.term_box_tl()
        term.term_cursor_goto(self.x + self.w - 1, self.y)
        term.term_box_tr()
        term.term_cursor_goto(self.x, self.y + self.h - 1)
        term.term_box_bl()
        term.term_cursor_goto(self.x + self.w - 1, self.y + self.h - 1)
        term.term_box_br()
        
        // Horizontal lines
        i = 1
        while i < self.w - 1 {
            term.term_cursor_goto(self.x + i, self.y)
            term.term_box_h()
            term.term_cursor_goto(self.x + i, self.y + self.h - 1)
            term.term_box_h()
            i = i + 1
        }
        
        // Vertical lines
        i = 1
        while i < self.h - 1 {
            term.term_cursor_goto(self.x, self.y + i)
            term.term_box_v()
            term.term_cursor_goto(self.x + self.w - 1, self.y + i)
            term.term_box_v()
            i = i + 1
        }
        
        // Title
        if self.title != "" {
            tlen = string.len(self.title)
            tx = self.x + (self.w - tlen - 2) / 2
            term.term_cursor_goto(tx, self.y)
            term.term_puts(" " + self.title + " ")
        }
        
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// Button - Clickable button
// ----------------------------------------------------------------------------
instance Button {
    int x
    int y
    int w
    int h
    str text
    int fg
    int bg
    int pressed
    int visible

    Button new(int x, int y, int w, str text) {
        self.x = x
        self.y = y
        self.w = w
        self.h = 3
        self.text = text
        self.fg = BLACK
        self.bg = WHITE
        self.pressed = 0
        self.visible = 1
    }
    
    void set_text(Button self, str text) {
        self.text = text
    }
    
    void set_colors(Button self, int fg, int bg) {
        self.fg = fg
        self.bg = bg
    }
    
    void click(Button self) {
        self.pressed = 1
    }
    
    void release(Button self) {
        self.pressed = 0
    }
    
    void render(Button self) {
        if self.visible == 0 { return }
        
        // Choose colors based on state
        if self.pressed {
            term.term_fg(WHITE)
            term.term_bg(BLUE)
        } else {
            term.term_fg(self.fg)
            term.term_bg(self.bg)
        }
        
        // Draw button background
        row = 0
        while row < 3 {
            term.term_cursor_goto(self.x, self.y + row)
            col = 0
            while col < self.w {
                term.term_putc(" ")
                col = col + 1
            }
            row = row + 1
        }
        
        // Draw text centered
        tlen = string.len(self.text)
        tx = self.x + (self.w - tlen) / 2
        term.term_cursor_goto(tx, self.y + 1)
        term.term_puts(self.text)
        
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// Panel - Container with border and title
// ----------------------------------------------------------------------------
instance Panel {
    int x
    int y
    int w
    int h
    str title
    int fg
    int bg
    int visible

    Panel new(int x, int y, int w, int h, str title) {
        self.x = x
        self.y = y
        self.w = w
        self.h = h
        self.title = title
        self.fg = WHITE
        self.bg = DEFAULT
        self.visible = 1
    }
    
    void set_title(Panel self, str title) {
        self.title = title
    }
    
    void set_colors(Panel self, int fg, int bg) {
        self.fg = fg
        self.bg = bg
    }
    
    void render(Panel self) {
        if self.visible == 0 { return }
        
        term.term_fg(self.fg)
        term.term_bg(self.bg)
        
        // Corners
        term.term_cursor_goto(self.x, self.y)
        term.term_box_tl()
        term.term_cursor_goto(self.x + self.w - 1, self.y)
        term.term_box_tr()
        term.term_cursor_goto(self.x, self.y + self.h - 1)
        term.term_box_bl()
        term.term_cursor_goto(self.x + self.w - 1, self.y + self.h - 1)
        term.term_box_br()
        
        // Lines
        i = 1
        while i < self.w - 1 {
            term.term_cursor_goto(self.x + i, self.y)
            term.term_box_h()
            term.term_cursor_goto(self.x + i, self.y + self.h - 1)
            term.term_box_h()
            i = i + 1
        }
        
        i = 1
        while i < self.h - 1 {
            term.term_cursor_goto(self.x, self.y + i)
            term.term_box_v()
            term.term_cursor_goto(self.x + self.w - 1, self.y + i)
            term.term_box_v()
            i = i + 1
        }
        
        // Title
        if self.title != "" {
            tlen = string.len(self.title)
            tx = self.x + (self.w - tlen - 2) / 2
            term.term_cursor_goto(tx, self.y)
            term.term_puts(" " + self.title + " ")
        }
        
        term.term_reset()
    }
}

// ----------------------------------------------------------------------------
// App - Application
// ----------------------------------------------------------------------------
instance App {
    int running
    int last_key
    int term_w
    int term_h
    str status

    App new() {
        self.running = 1
        self.last_key = 0
        self.term_w = 80
        self.term_h = 24
        self.status = ""
    }
    
    void set_status(App self, str text) {
        self.status = text
    }
    
    int handle_input(App self) {
        key = term.term_read_key()
        self.last_key = key
        
        if key == KEY_ESCAPE { self.running = 0 }
        if key == 113 { self.running = 0 }
        
        return key
    }
    
    void draw_status(App self) {
        if self.status == "" { return }
        term.term_cursor_goto(0, self.term_h - 1)
        term.term_reverse(1)
        term.term_puts(self.status)
        term.term_reset()
    }
    
    void run(App self) {
        term.term_enter_raw()
        term.term_cursor_hide()
        term.term_clear()
        
        while self.running {
            term.term_clear()
            self.draw_status()
            term.term_flush()
            self.handle_input()
        }
        
        term.term_cursor_show()
        term.term_exit_raw()
        term.term_clear()
    }
}

// ----------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------

void clear() { term.term_clear() }
void refresh() { term.term_flush() }
int get_key() { return term.term_read_key() }
void sleep(int ms) { term.term_sleep(ms) }
void init() { term.term_enter_raw(); term.term_cursor_hide() }
void cleanup() { term.term_cursor_show(); term.term_exit_raw() }

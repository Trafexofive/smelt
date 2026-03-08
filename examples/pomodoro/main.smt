module main

import ncurses

// Pomodoro timer: 25 minutes work, 5 minutes break
const WORK_SECS = 25 * 60
const BREAK_SECS = 5 * 60

fn draw_screen(void* win, int mins, int secs, int work_mode) {
    ncurses.wclear(win)
    ncurses.mvwaddstr(win, 2, 15, "=== POMODORO TIMER ===")
    
    if work_mode {
        ncurses.mvwaddstr(win, 5, 18, "WORK TIME")
    } else {
        ncurses.mvwaddstr(win, 5, 18, "BREAK TIME")
    }
    
    ncurses.mvwaddstr(win, 7, 16, "Time: ")
    ncurses.mvwaddstr(win, 10, 10, "Press q to quit, s to skip phase")
    ncurses.wrefresh(win)
}

int main() {
    ncurses.initscr()
    ncurses.cbreak()
    ncurses.noecho()
    ncurses.keypad(ncurses.stdscr, true)
    ncurses.curs_set(0)
    
    int total_secs = WORK_SECS
    int work_mode = 1
    int running = 1
    
    while running {
        draw_screen(ncurses.stdscr, total_secs / 60, total_secs % 60, work_mode)
        
        int ch = ncurses.wgetch(ncurses.stdscr)
        if ch == 113 {
            running = 0
        } else if ch == 115 {
            if work_mode {
                total_secs = BREAK_SECS
                work_mode = 0
            } else {
                total_secs = WORK_SECS
                work_mode = 1
            }
        } else {
            if total_secs > 0 {
                total_secs = total_secs - 1
            } else {
                if work_mode {
                    total_secs = BREAK_SECS
                    work_mode = 0
                } else {
                    total_secs = WORK_SECS
                    work_mode = 1
                }
            }
        }
    }
    
    ncurses.endwin()
    return 0
}

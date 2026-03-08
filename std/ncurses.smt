module ncurses

extern "ncurses.h" {
    void* initscr()
    int endwin()
    int wrefresh(void* win)
    int wclear(void* win)
    int mvwaddstr(void* win, int y, int x, str s)
    int wgetch(void* win)
    int keypad(void* win, bool bf)
    int curs_set(int visibility)
    int noecho()
    int cbreak()
    void* stdscr
}

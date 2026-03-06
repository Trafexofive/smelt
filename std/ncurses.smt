module ncurses

extern "ncurses.h" {

    int initscr()
    int endwin()
    int cbreak()
    int noecho()
    int keypad(any win, bool bf)
    int printw(str fmt, ...)
    int refresh()
    int getch()
}

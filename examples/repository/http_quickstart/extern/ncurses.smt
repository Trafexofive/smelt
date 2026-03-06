module extern.ncurses

extern "ncurses.h" {
    int initscr()
    int endwin()
    int cbreak()
    int noecho()
    int refresh()
    int getch()
}

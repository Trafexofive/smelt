module bindings.ncurses

extern "ncurses.h" {
    any initscr()
    int endwin()
    int cbreak()
    int noecho()
    int refresh()
    int getch()
}

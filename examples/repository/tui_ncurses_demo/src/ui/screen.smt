module ui.screen

extern "ncurses.h" {
    int initscr()
    int endwin()
    int cbreak()
    int noecho()
    int refresh()
}

int boot() {
    initscr()
    cbreak()
    noecho()
    refresh()
    endwin()
    return 0
}

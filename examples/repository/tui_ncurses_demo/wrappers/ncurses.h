#ifndef PROJECT_NCURSES_H
#define PROJECT_NCURSES_H

#include <curses.h>

/* Keep the subset explicit so `smelt bind` can generate stable extern stubs. */
WINDOW* initscr(void);
int endwin(void);
int cbreak(void);
int noecho(void);
int refresh(void);
int getch(void);

#endif

module ui.terminal

import bindings.ncurses

instance Terminal {
    bool ready

    Terminal new() {
        self.ready = false
    }

    int enter_raw(self) {
        if self.ready {
            return 0
        }
        bindings.ncurses.initscr()
        bindings.ncurses.cbreak()
        bindings.ncurses.noecho()
        self.ready = true
        return 0
    }

    int repaint(self) {
        if !self.ready {
            return 1
        }
        bindings.ncurses.refresh()
        return 0
    }

    int leave_raw(self) {
        if !self.ready {
            return 0
        }
        bindings.ncurses.endwin()
        self.ready = false
        return 0
    }
}

module ui.screen

import terminal

int boot() {
    term = Terminal.new()
    term.enter_raw()
    term.repaint()
    term.leave_raw()
    return 0
}

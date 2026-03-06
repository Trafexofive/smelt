module cmd.run

import shell

int run_command(str command) {
    return shell.exec(command)
}

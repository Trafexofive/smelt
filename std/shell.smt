module shell

extern "smelt_shell.h" {
    int smelt_shell_exec(str cmd)
}

int exec(str cmd) {
    return smelt_shell_exec(cmd)
}

int system(str cmd) {
    return smelt_shell_exec(cmd)
}

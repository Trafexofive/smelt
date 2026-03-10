#include "smelt_runtime.h"

#include <stdlib.h>

int smelt_shell_exec(const char* cmd) {
    if (!cmd) {
        return -1;
    }
    return system(cmd);
}

#ifndef SMELT_RUNTIME_SHELL_H
#define SMELT_RUNTIME_SHELL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Execute shell command, returning process exit code (or -1 on launcher failure). */
int smelt_shell_exec(const char* cmd);

#ifdef __cplusplus
}
#endif

#endif

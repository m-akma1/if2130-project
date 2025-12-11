#include "../lib/stdio.h"
#include "user-shell.h"

void cmd_help(struct ShellContext *ctx, int argc, char **argv) {
    (void) ctx;
    (void) argc;
    (void) argv;

    for (size_t i = 0; i < g_shell_command_count; i++) {
        printf("%-5s - %-20s %s\n",
               g_shell_commands[i].name,
               g_shell_commands[i].usage,
               g_shell_commands[i].description);
    }
}

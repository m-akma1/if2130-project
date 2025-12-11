#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

void cmd_rm(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 2) {
		printf("Usage: rm <name>\n");
		return;
	}

	if (shell_is_special_dir_entry(argv[1])) {
		printf("rm: refusing to remove %s\n", argv[1]);
		return;
	}

	int status = shell_delete_entry(ctx->cwd_inode, argv[1]);
	if (status != 0) {
		printf("rm: %s (%d)\n", shell_fs_error_string(status), status);
	}
}

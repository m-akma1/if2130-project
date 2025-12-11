#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

void cmd_mv(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 3) {
		printf("Usage: mv <old> <new>\n");
		return;
	}

	if (shell_is_special_dir_entry(argv[1]) || shell_is_special_dir_entry(argv[2])) {
		printf("mv: invalid name\n");
		return;
	}

	int status = shell_rename_entry_in_dir(ctx->cwd_inode, argv[1], argv[2]);
	if (status != 0) {
		printf("mv: %s (%d)\n", shell_fs_error_string(status), status);
	}
}

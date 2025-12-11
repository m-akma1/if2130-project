#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

void cmd_ls(struct ShellContext *ctx, int argc, char **argv) {
	const char *target = (argc > 1) ? argv[1] : ".";
	uint8_t buffer[DIR_BUFFER_SIZE] = {0};
	int status = 0;

	if (strcmp(target, ".") == 0) {
		status = shell_load_directory(ctx->cwd_inode, buffer, sizeof(buffer), NULL);
	} else if (strcmp(target, "..") == 0) {
		uint8_t parent_buf[DIR_BUFFER_SIZE] = {0};
		status = shell_load_directory(ctx->cwd_inode, parent_buf, sizeof(parent_buf), NULL);
		if (status == 0) {
			struct EXT2DirectoryEntry *entry = shell_find_entry(parent_buf, sizeof(parent_buf), "..");
			if (entry == NULL) {
				status = 1;
			} else {
				status = shell_load_directory(entry->inode, buffer, sizeof(buffer), NULL);
			}
		}
	} else {
		status = shell_load_child_directory(ctx->cwd_inode, target, buffer, sizeof(buffer), NULL);
	}

	if (status != 0) {
		printf("ls: %s (%d)\n", shell_fs_error_string(status), status);
		return;
	}
	shell_print_directory_listing(buffer, sizeof(buffer));
}

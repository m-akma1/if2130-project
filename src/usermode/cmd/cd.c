#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

void cmd_cd(struct ShellContext *ctx, int argc, char **argv) {
	const char *target = (argc > 1) ? argv[1] : "/";
	if (strcmp(target, "/") == 0) {
		ctx->cwd_inode = ROOT_INODE;
		shell_path_reset(ctx);
		return;
	}
	if (strcmp(target, ".") == 0) {
		return;
	}

	uint8_t buffer[DIR_BUFFER_SIZE] = {0};
	if (strcmp(target, "..") == 0) {
		int status = shell_load_directory(ctx->cwd_inode, buffer, sizeof(buffer), NULL);
		if (status != 0) {
			printf("cd: %s (%d)\n", shell_fs_error_string(status), status);
			return;
		}
		struct EXT2DirectoryEntry *entry = shell_find_entry(buffer, sizeof(buffer), "..");
		if (entry == NULL) {
			printf("cd: parent not found\n");
			return;
		}
		ctx->cwd_inode = entry->inode;
		shell_path_pop(ctx);
		return;
	}

	uint32_t next_inode = 0;
	int status = shell_load_child_directory(ctx->cwd_inode, target, buffer, sizeof(buffer), &next_inode);
	if (status != 0) {
		printf("cd: %s (%d)\n", shell_fs_error_string(status), status);
		return;
	}
	ctx->cwd_inode = next_inode;
	shell_path_push(ctx, target);
}

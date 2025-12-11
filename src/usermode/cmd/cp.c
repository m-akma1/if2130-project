#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

static uint8_t s_file_buffer[FILE_BUFFER_SIZE];

void cmd_cp(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 3) {
		printf("Usage: cp <src> <dst>\n");
		return;
	}

	int status = shell_read_file_into(ctx->cwd_inode, argv[1], s_file_buffer, FILE_BUFFER_SIZE);
	if (status != 0) {
		printf("cp: %s (%d)\n", shell_fs_error_string(status), status);
		return;
	}

	size_t length = strnlen_s((char *) s_file_buffer, FILE_BUFFER_SIZE);
	status = shell_write_file_from(ctx->cwd_inode, argv[2], s_file_buffer, (uint32_t) length);
	if (status != 0) {
		printf("cp: %s (%d)\n", shell_fs_error_string(status), status);
	}
}

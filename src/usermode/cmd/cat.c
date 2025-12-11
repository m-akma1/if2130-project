#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

static uint8_t s_file_buffer[FILE_BUFFER_SIZE];

void cmd_cat(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 2) {
		printf("Usage: cat <file>\n");
		return;
	}

	int status = shell_read_file_into(ctx->cwd_inode, argv[1], s_file_buffer, FILE_BUFFER_SIZE);
	if (status != 0) {
		printf("cat: %s (%d)\n", shell_fs_error_string(status), status);
		return;
	}

	s_file_buffer[FILE_BUFFER_SIZE - 1] = '\0';
	puts((char *) s_file_buffer);
}

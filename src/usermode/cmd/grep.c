#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

static uint8_t s_file_buffer[FILE_BUFFER_SIZE];

void cmd_grep(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 3) {
		printf("Usage: grep <pattern> <file>\n");
		return;
	}

	const char *pattern = argv[1];
	if (pattern[0] == '\0') {
		printf("grep: empty pattern\n");
		return;
	}

	int status = shell_read_file_into(ctx->cwd_inode, argv[2], s_file_buffer, FILE_BUFFER_SIZE);
	if (status != 0) {
		printf("grep: %s (%d)\n", shell_fs_error_string(status), status);
		return;
	}

	s_file_buffer[FILE_BUFFER_SIZE - 1] = '\0';
	char *line = (char *) s_file_buffer;
	while (*line != '\0') {
		char *next = strchr(line, '\n');
		if (next != NULL) {
			*next = '\0';
		}
		if (strstr(line, pattern) != NULL) {
			printf("%s\n", line);
		}
		if (next == NULL) {
			break;
		}
		line = next + 1;
	}
}

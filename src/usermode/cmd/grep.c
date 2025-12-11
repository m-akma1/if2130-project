#include "../lib/stdio.h"
#include "../lib/string.h"
#include "user-shell.h"

static uint8_t s_file_buffer[FILE_BUFFER_SIZE];

static void grep_stream_lines(const char *pattern) {
	char line[FILE_BUFFER_SIZE];
	while (true) {
		ssize_t len = read_line(line, sizeof(line));
		if (len < 0) {
			break;
		}
		if (strstr(line, pattern) != NULL) {
			printf("%s\n", line);
		}
	}
}

static void grep_buffer_lines(char *buffer, const char *pattern) {
	char *line = buffer;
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

void cmd_grep(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 2) {
		printf("Usage: grep <pattern> [file|-]\n");
		return;
	}

	const char *pattern = argv[1];
	if (pattern[0] == '\0') {
		printf("grep: empty pattern\n");
		return;
	}

	bool use_stdin = (argc < 3) || (strcmp(argv[2], "-") == 0);
	if (use_stdin) {
		grep_stream_lines(pattern);
		return;
	}

	int status = shell_read_file_into(ctx->cwd_inode, argv[2], s_file_buffer, FILE_BUFFER_SIZE);
	if (status != 0) {
		printf("grep: %s (%d)\n", shell_fs_error_string(status), status);
		return;
	}

	s_file_buffer[FILE_BUFFER_SIZE - 1] = '\0';
	grep_buffer_lines((char *) s_file_buffer, pattern);
}

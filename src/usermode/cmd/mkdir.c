#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

void cmd_mkdir(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 2) {
		printf("Usage: mkdir <name>\n");
		return;
	}

	const char *name = argv[1];
	if (shell_is_special_dir_entry(name)) {
		printf("mkdir: invalid name\n");
		return;
	}

	char name_buf[EXT2_MAX_NAME + 1];
	size_t len = 0;
	if (!shell_copy_component(name, name_buf, &len)) {
		printf("mkdir: invalid name\n");
		return;
	}

	struct EXT2DriverRequest request;
	if (!shell_prepare_request(&request, ctx->cwd_inode, name_buf, len, true, NULL, 0)) {
		printf("mkdir: failed to prepare request\n");
		return;
	}

	int status = fwrite((uint32_t) &request);
	if (status != 0) {
		printf("mkdir: %s (%d)\n", shell_fs_error_string(status), status);
	}
}

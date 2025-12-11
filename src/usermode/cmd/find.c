#include "../stdio.h"
#include "../../header/stdlib/string.h"
#include "user-shell.h"

static void walk_find(uint32_t inode, const char *prefix, const char *needle, int depth);

void cmd_find(struct ShellContext *ctx, int argc, char **argv) {
	if (argc < 2) {
		printf("Usage: find <needle>\n");
		return;
	}
	walk_find(ctx->cwd_inode, ctx->cwd_path, argv[1], 0);
}

static void walk_find(uint32_t inode, const char *prefix, const char *needle, int depth) {
	if (depth > FIND_MAX_DEPTH) {
		return;
	}

	uint8_t buffer[DIR_BUFFER_SIZE] = {0};
	if (shell_load_directory(inode, buffer, sizeof(buffer), NULL) != 0) {
		return;
	}

	size_t offset = 0;
	while (offset + sizeof(struct EXT2DirectoryEntry) <= sizeof(buffer)) {
		struct EXT2DirectoryEntry *entry = shell_dir_entry_at(buffer, sizeof(buffer), offset);
		if (entry == NULL) {
			break;
		}
		if (entry->rec_len < sizeof(struct EXT2DirectoryEntry) ||
			offset + entry->rec_len > sizeof(buffer) ||
			entry->inode == 0) {
			break;
		}

		size_t name_len = entry->name_len;
		if (name_len > 0 && name_len <= EXT2_MAX_NAME) {
			char name[EXT2_MAX_NAME + 1];
			memcpy(name, shell_dir_entry_name_ptr(entry), name_len);
			name[name_len] = '\0';
			if (!shell_is_special_dir_entry(name)) {
				char next_prefix[PATH_BUFFER_SIZE];
				if (strcmp(prefix, "/") == 0) {
					snprintf(next_prefix, sizeof(next_prefix), "/%s", name);
				} else {
					snprintf(next_prefix, sizeof(next_prefix), "%s/%s", prefix, name);
				}
				if (strstr(name, needle) != NULL) {
					printf("%s\n", next_prefix);
				}
				if (entry->file_type == EXT2_FT_DIR) {
					walk_find(entry->inode, next_prefix, needle, depth + 1);
				}
			}
		}
		offset += entry->rec_len;
	}
}

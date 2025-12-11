#include <stdint.h>
#include <stdbool.h>

#include "../../header/driver/disk.h"
#include "../syscall.h"
#include "../lib/stdio.h"
#include "../lib/string.h"
#include "../lib/stdlib.h"
#include "user-shell.h"

// Helpers ------------------------------------------------

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

/**
 * @brief Initiate the shell
 * @param ctx Current working directory (context)
 */
static void shell_init(struct ShellContext *ctx) {
    ctx->cwd_inode = ROOT_INODE;
    shell_path_reset(ctx);
    printf("\n");
    printf(" __          __  _                          \n");
    printf(" \\ \\        / / | |                         \n");
    printf("  \\ \\  /\\  / /__| | ___ ___  _ __ ___   ___ \n");
    printf("   \\ \\/  \\/ / _ \\ |/ __/ _ \\| '_ ` _ \\ / _ \n");
    printf("    \\  /\\  /  __/ | (_| (_) | | | | | |  __/\n");
    printf("     \\/  \\/ \\___|_|\\___\\___/|_| |_|_|_|\\___|\n");
    printf(" __         ________   _  ____    _____\n");
    printf(" | |        |__   __| (_)/ __ \\ / ____|     \n");
    printf(" | |_ ___      | | ___ _| |  | | (___       \n");
    printf(" | __/ _ \\     | |/ _ \\ | |  | |\\___ \\      \n");
    printf(" | || (_) |    | |  __/ | |__| |____) |     \n");
    printf("  \\__\\___/     |_|\\___|_|\\____/|_____/      \n");
    printf("      _  \n");
    printf("  _  \\ \\                                    \n");
    printf(" (_)  | |                                   \n");
    printf("      | |                                   \n");
    printf("  _   | |                                   \n");
    printf(" (_)  | |                                   \n");
    printf("     /_/                                    \n");
    printf("                                            \n");
    printf("\n");
}

/**
 * Print the shell prompt: current directory and user (TODO: multi user support)
 */
static void shell_prompt(const struct ShellContext *ctx) {
    printf("user@TeiOS:%s$ ", ctx->cwd_path);
}

static int tokenize(char *line, char **argv, int max_tokens) {
    int count = 0;
    char *state = NULL;
    char *token = strtok_r(line, " \t", &state);
    while (token != NULL && count < max_tokens) {
        argv[count++] = token;
        token = strtok_r(NULL, " \t", &state);
    }
    return count;
}

// --------------------------------------------------------

const struct CommandSpec g_shell_commands[] = {
    {"cd",    cmd_cd,    "cd [dir]",           "Change the current directory"},
    {"ls",    cmd_ls,    "ls [dir]",           "List directory contents"},
    {"mkdir", cmd_mkdir, "mkdir <name>",       "Create a directory"},
    {"cat",   cmd_cat,   "cat <file>",         "Print file contents"},
    {"cp",    cmd_cp,    "cp <src> <dst>",     "Copy a file"},
    {"rm",    cmd_rm,    "rm <name>",          "Delete a file or empty directory"},
    {"mv",    cmd_mv,    "mv <old> <new>",     "Rename a file within the current directory"},
    {"find",  cmd_find,  "find <needle>",      "Recursively search for names"},
    {"grep",  cmd_grep,  "grep <pat> <file>",  "Print lines containing a pattern"},
    {"help",  cmd_help,  "help",               "Show available commands"},
};

const size_t g_shell_command_count = ARRAY_SIZE(g_shell_commands);

/**
 * @brief Main entry for the shell process
 * 
 * 1. Initiate the shell 
 * 2. Print prompt
 * 3. Read user input
 * 4. Tokenize input
 * 5. Find and execute command
 * 6. Repeat :)
 */
int main(void) {
    struct ShellContext ctx;
    shell_init(&ctx);

    char line[INPUT_MAX];
    char *argv[TOKEN_MAX];

    while (true) {
        shell_prompt(&ctx);
        ssize_t read = read_line(line, sizeof(line));
        if (read < 0) {
            continue;
        }
        strtrim(line);
        if (line[0] == '\0') {
            continue;
        }

        int argc = tokenize(line, argv, TOKEN_MAX);
        if (argc == 0) {
            continue;
        }

        bool handled = false;
        for (size_t i = 0; i < g_shell_command_count; i++) {
            if (strcmp(argv[0], g_shell_commands[i].name) == 0) {
                g_shell_commands[i].handler(&ctx, argc, argv);
                handled = true;
                break;
            }
        }

        if (!handled) {
            printf("Unknown command: %s\n", argv[0]);
        }
    }
    return 0;
}

bool shell_copy_component(const char *input, char *out, size_t *len_out) {
    if (input == NULL) {
        return false;
    }
    size_t len = strnlen_s(input, EXT2_MAX_NAME);
    if (len == 0) {
        return false;
    }
    if (len == EXT2_MAX_NAME && input[len] != '\0') {
        return false;
    }
    memcpy(out, input, len);
    out[len] = '\0';
    if (len_out != NULL) {
        *len_out = len;
    }
    return true;
}

bool shell_is_special_dir_entry(const char *name) {
    return (strcmp(name, ".") == 0) || (strcmp(name, "..") == 0);
}

const char *shell_fs_error_string(int code) {
    switch (code) {
        case 0:  return "ok";
        case 1:  return "not found";
        case 2:  return "invalid state";
        case 3:  return "parent invalid";
        case 4:  return "insufficient space";
        default: return "unknown";
    }
}

struct EXT2DirectoryEntry *shell_dir_entry_at(uint8_t *buffer, size_t buf_size, size_t offset) {
    if (buffer == NULL) {
        return NULL;
    }
    if (offset + sizeof(struct EXT2DirectoryEntry) > buf_size) {
        return NULL;
    }
    return (struct EXT2DirectoryEntry *) (buffer + offset);
}

char *shell_dir_entry_name_ptr(struct EXT2DirectoryEntry *entry) {
    return (char *) entry + sizeof(struct EXT2DirectoryEntry);
}

bool shell_prepare_request(
    struct EXT2DriverRequest *req, 
    uint32_t parent_inode, 
    const char *name,
    size_t name_len, 
    bool is_dir, 
    void *buf, 
    uint32_t buf_size
) {
    if (name_len == 0 || name_len > EXT2_MAX_NAME) {
        return false;
    }
    req->buf = buf;
    req->name = (char *) name;
    req->name_len = (uint8_t) name_len;
    req->parent_inode = parent_inode;
    req->buffer_size = buf_size;
    req->is_directory = is_dir;
    return true;
}

int shell_load_directory(
    uint32_t inode, 
    uint8_t *buffer, 
    size_t buf_size, 
    uint32_t *out_inode
) {
    static const char dot[] = ".";
    struct EXT2DriverRequest request;
    if (!shell_prepare_request(&request, inode, dot, 1, true, buffer, (uint32_t) buf_size)) {
        return -1;
    }
    int status = fread_dir((uint32_t) &request);
    if (status == 0 && out_inode != NULL) {
        struct EXT2DirectoryEntry *entry = shell_dir_entry_at(buffer, buf_size, 0);
        if (entry != NULL) {
            *out_inode = entry->inode;
        }
    }
    return status;
}

int shell_load_child_directory(
    uint32_t parent_inode, 
    const char *name, 
    uint8_t *buffer, 
    size_t buf_size, 
    uint32_t *out_inode
) {
    char name_buf[EXT2_MAX_NAME + 1];
    size_t len = 0;
    if (!shell_copy_component(name, name_buf, &len)) {
        return -1;
    }
    struct EXT2DriverRequest request;
    if (!shell_prepare_request(&request, parent_inode, name_buf, len, true, buffer, (uint32_t) buf_size)) {
        return -1;
    }
    int status = fread_dir((uint32_t) &request);
    if (status == 0 && out_inode != NULL) {
        struct EXT2DirectoryEntry *entry = shell_dir_entry_at(buffer, buf_size, 0);
        if (entry != NULL) {
            *out_inode = entry->inode;
        }
    }
    return status;
}

struct EXT2DirectoryEntry *shell_find_entry(
    uint8_t *buffer, 
    size_t buf_size, 
    const char *name
) {
    size_t target_len = strlen(name);
    size_t offset = 0;
    while (offset + sizeof(struct EXT2DirectoryEntry) <= buf_size) {
        struct EXT2DirectoryEntry *entry = shell_dir_entry_at(buffer, buf_size, offset);
        if (entry == NULL) {
            break;
        }
        if (entry->rec_len < sizeof(struct EXT2DirectoryEntry) ||
            offset + entry->rec_len > buf_size ||
            entry->inode == 0) {
            break;
        }
        size_t entry_len = entry->name_len;
        if (entry_len == target_len && entry_len <= EXT2_MAX_NAME) {
            char temp[EXT2_MAX_NAME + 1];
            memcpy(temp, shell_dir_entry_name_ptr(entry), entry_len);
            temp[entry_len] = '\0';
            if (strcmp(temp, name) == 0) {
                return entry;
            }
        }
        offset += entry->rec_len;
    }
    return NULL;
}

void shell_print_directory_listing(uint8_t *buffer, size_t buf_size) {
    size_t offset = 0;
    while (offset + sizeof(struct EXT2DirectoryEntry) <= buf_size) {
        struct EXT2DirectoryEntry *entry = shell_dir_entry_at(buffer, buf_size, offset);
        if (entry == NULL) {
            break;
        }
        if (entry->rec_len < sizeof(struct EXT2DirectoryEntry) ||
            offset + entry->rec_len > buf_size ||
            entry->inode == 0) {
            break;
        }
        size_t name_len = entry->name_len;
        if (name_len > 0 && name_len <= EXT2_MAX_NAME) {
            char name[EXT2_MAX_NAME + 1];
            memcpy(name, shell_dir_entry_name_ptr(entry), name_len);
            name[name_len] = '\0';
            if (!shell_is_special_dir_entry(name)) {
                printf("%s%s\n", name, (entry->file_type == EXT2_FT_DIR) ? "/" : "");
            }
        }
        offset += entry->rec_len;
    }
}

void shell_path_reset(struct ShellContext *ctx) {
    ctx->cwd_path[0] = '/';
    ctx->cwd_path[1] = '\0';
}

void shell_path_push(struct ShellContext *ctx, const char *segment) {
    if (segment == NULL || segment[0] == '\0') {
        return;
    }
    size_t current_len = strlen(ctx->cwd_path);
    size_t segment_len = strlen(segment);
    if (current_len == 1 && ctx->cwd_path[0] == '/') {
        if (1 + segment_len >= PATH_BUFFER_SIZE) {
            printf("Path too long\n");
            return;
        }
        snprintf(ctx->cwd_path, PATH_BUFFER_SIZE, "/%s", segment);
    } else {
        if (current_len + 1 + segment_len >= PATH_BUFFER_SIZE) {
            printf("Path too long\n");
            return;
        }
        ctx->cwd_path[current_len] = '/';
        memcpy(&ctx->cwd_path[current_len + 1], segment, segment_len + 1);
    }
}

void shell_path_pop(struct ShellContext *ctx) {
    size_t len = strlen(ctx->cwd_path);
    if (len <= 1) {
        shell_path_reset(ctx);
        return;
    }
    char *last = strrchr(ctx->cwd_path, '/');
    if (last == ctx->cwd_path) {
        shell_path_reset(ctx);
    } else if (last != NULL) {
        *last = '\0';
    }
}

int shell_read_file_into(
    uint32_t parent_inode, 
    const char *name, 
    uint8_t *buffer, 
    uint32_t buffer_size
) {
    char name_buf[EXT2_MAX_NAME + 1];
    size_t len = 0;
    if (!shell_copy_component(name, name_buf, &len)) {
        return -1;
    }
    struct EXT2DriverRequest request;
    if (!shell_prepare_request(&request, parent_inode, name_buf, len, false, buffer, buffer_size)) {
        return -1;
    }
    return fread((uint32_t) &request);
}

int shell_write_file_from(
    uint32_t parent_inode, 
    const char *name, 
    const void *buffer, 
    uint32_t size
) {
    char name_buf[EXT2_MAX_NAME + 1];
    size_t len = 0;
    if (!shell_copy_component(name, name_buf, &len)) {
        return -1;
    }
    struct EXT2DriverRequest request;
    if (!shell_prepare_request(&request, parent_inode, name_buf, len, false, (void *) buffer, size)) {
        return -1;
    }
    return fwrite((uint32_t) &request);
}

int shell_delete_entry(uint32_t parent_inode, const char *name) {
    char name_buf[EXT2_MAX_NAME + 1];
    size_t len = 0;
    if (!shell_copy_component(name, name_buf, &len)) {
        return -1;
    }
    struct EXT2DriverRequest request;
    if (!shell_prepare_request(&request, parent_inode, name_buf, len, false, NULL, 0)) {
        return -1;
    }
    return fdelete((uint32_t) &request);
}

int shell_rename_entry_in_dir(uint32_t parent_inode, const char *old_name, const char *new_name) {
    char old_buf[EXT2_MAX_NAME + 1];
    char new_buf[EXT2_MAX_NAME + 1];
    size_t old_len = 0;
    size_t new_len = 0;
    if (!shell_copy_component(old_name, old_buf, &old_len)) {
        return -1;
    }
    if (!shell_copy_component(new_name, new_buf, &new_len)) {
        return -1;
    }
    struct EXT2DriverRequest request;
    if (!shell_prepare_request(&request, parent_inode, old_buf, old_len, false, new_buf, (uint32_t) new_len)) {
        return -1;
    }
    return frename((uint32_t) &request);
}
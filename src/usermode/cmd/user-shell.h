#ifndef USER_SHELL_H
#define USER_SHELL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../../header/filesystem/ext2.h"

#define ROOT_INODE            1U
#define INPUT_MAX            256
#define TOKEN_MAX              8
#define EXT2_MAX_NAME        255
#define DIR_BUFFER_SIZE (BLOCK_SIZE * 16)
#define FILE_BUFFER_SIZE (BLOCK_SIZE * 32)
#define PATH_BUFFER_SIZE     128
#define FIND_MAX_DEPTH         8

/**
 * @brief Shell context structure holding current working directory info.
 * TODO: add multi user support
 */
struct ShellContext {
	uint32_t cwd_inode;
	char cwd_path[PATH_BUFFER_SIZE];
};

/**
 * @brief Command specification structure holding command metadata and handler.
 * @note Useful for help command
 */
struct CommandSpec {
	const char *name;
	void (*handler)(struct ShellContext *ctx, int argc, char **argv);
	const char *usage;
	const char *description;
};

// All commands
extern const struct CommandSpec g_shell_commands[];

// Commands count
extern const size_t g_shell_command_count;

/**
 * @brief Get human-readable filesystem error string from code.
 * @param code Error code
 * @return Corresponding error string
 */
const char *shell_fs_error_string(int code);

/**
 * @brief Copy a path component into a buffer, ensuring it fits and is valid.
 */
bool shell_copy_component(const char *input, char *out, size_t *len_out);

/**
 * @brief Check if a name is a special directory entry ('.' or '..').
 */
bool shell_is_special_dir_entry(const char *name);

/**
 * @brief Prepare a request to the EXT2 driver (filling the struct).
 */
bool shell_prepare_request(
    struct EXT2DriverRequest *req, 
    uint32_t parent_inode, 
    const char *name,
    size_t name_len, 
    bool is_dir, 
    void *buf, 
    uint32_t buf_size
);

/**
 * @brief Get a directory entry at a specific offset within a buffer.
 */
struct EXT2DirectoryEntry *shell_dir_entry_at(
    uint8_t *buffer, 
    size_t buf_size, 
    size_t offset
);

/**
 * @brief Get pointer to the string name of a directory entry.
 */
char *shell_dir_entry_name_ptr(struct EXT2DirectoryEntry *entry);

/**
 * @brief Load the contents of a directory into a buffer.
 */
int shell_load_directory(
    uint32_t inode, 
    uint8_t *buffer, 
    size_t buf_size, 
    uint32_t *out_inode
);

/**
 * @brief Load a child directory by name from a parent directory inode.
 */
int shell_load_child_directory(
    uint32_t parent_inode, 
    const char *name, 
    uint8_t *buffer,
    size_t buf_size, 
    uint32_t *out_inode
);

/**
 * @brief Find a directory entry by name within a directory buffer.
 */
struct EXT2DirectoryEntry *shell_find_entry(
    uint8_t *buffer, 
    size_t buf_size, 
    const char *name
);

/**
 * @brief Print a directory listing from a buffer.
 */
void shell_print_directory_listing(uint8_t *buffer, size_t buf_size);

/**
 * @brief Reset the current working directory path to root.
 */
void shell_path_reset(struct ShellContext *ctx);

/**
 * @brief Push a path segment onto the current working directory path.
 */
void shell_path_push(struct ShellContext *ctx, const char *segment);

/**
 * @brief Pop the last path segment from the current working directory path.
 */
void shell_path_pop(struct ShellContext *ctx);

/**
 * @brief Read a file into a buffer.
 */
int shell_read_file_into(uint32_t parent_inode, 
    const char *name, 
    uint8_t *buffer,
    uint32_t buffer_size
);

/**
 * @brief Write a file from a buffer
 */
int shell_write_file_from(
    uint32_t parent_inode, 
    const char *name, 
    const void *buffer,
    uint32_t size
);

/**
 * @brief Delete an entry based on the name
 */
int shell_delete_entry(uint32_t parent_inode, const char *name);

/**
 * @brief Rename an entry within a directory
 */
int shell_rename_entry_in_dir(
    uint32_t parent_inode, 
    const char *old_name, 
    const char *new_name
);

/**
 * @brief Change Directory 
 */
void cmd_cd(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief List Directory contents
 */
void cmd_ls(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Make Directory
 */
void cmd_mkdir(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Concatenate and print file contents
 */
void cmd_cat(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Copy a file
 */
void cmd_cp(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Remove a file
 */
void cmd_rm(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Move a file
 */
void cmd_mv(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Find file/folder that matches the argument
 */
void cmd_find(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Global regular expression pattern search in a file
 */
void cmd_grep(struct ShellContext *ctx, int argc, char **argv);

/**
 * @brief Self explanatory
 */
void cmd_help(struct ShellContext *ctx, int argc, char **argv);

#endif
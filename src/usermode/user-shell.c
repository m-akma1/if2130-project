#include <stdint.h>
#include <stdbool.h>
#include "stdio.h"
#include "syscall.h"
#include "../header/filesystem/ext2.h"
#include "../header/driver/disk.h"
#include "../header/stdlib/string.h"
#include "../header/stdlib/stdlib.h"

/**
 * @brief Retrieve the human-readable name stored after a directory entry header.
 * @param entry Pointer to the directory entry metadata.
 * @return Pointer to the first character of the entry name.
 */
char *get_entry_name(void *entry){
    //strukturnya tuh, [EXT2DirectoryEntry][name][padding], biar ukuran string name tuh bisa berubah ubah, ga statis
    return (char *) entry + sizeof(struct EXT2DirectoryEntry);
}

/**
 * @brief Access a directory entry located at a specific byte offset.
 * @param ptr   Base pointer to the directory block buffer.
 * @param offset Byte offset where the entry resides.
 * @return Pointer to the EXT2 directory entry structure.
 */
struct EXT2DirectoryEntry *get_directory_entry(void *ptr, uint32_t offset){
    return (struct EXT2DirectoryEntry *) ((uint8_t *) ptr + offset);
}

/**
 * @brief Obtain the next directory entry based on the current record length.
 * @param entry Pointer to the current EXT2 directory entry.
 * @return Pointer to the next entry in the same block.
 */
struct EXT2DirectoryEntry *get_next_directory_entry(struct EXT2DirectoryEntry *entry){
    return (struct EXT2DirectoryEntry *) ((uint8_t *) entry + entry->rec_len);
}

/**
 * @brief Print file contents to the console.
 * @param filename     Null-terminated filename to read.
 * @param currentnode  Inode of the directory containing the file.
 */
void cat(char *filename,int currentnode){
    struct BlockBuffer bl[2] = {0};
    struct EXT2DriverRequest request = {
        .buf          = bl,
        .name         = filename,
        .parent_inode = currentnode,
        .buffer_size  = BLOCK_SIZE * 16,
        .name_len     = strlen(filename),
    };
    int32_t retcode = fread((uint32_t) &request);
    if (retcode == 0) {
        puts((char *) bl);
    } else {
        puts("Error reading file\n");
    }
    puts("\n");
}

/**
 * @brief List directory entries in the current inode.
 * @param currentnode Inode number of the active directory.
 */
void ls(int currentnode){
    struct BlockBuffer bl[2] = {0};
    struct EXT2DriverRequest request = {
        .buf          = bl,
        .name         = ".",
        .parent_inode = currentnode,
        .buffer_size  = BLOCK_SIZE * 16,
        .name_len     = 1,
        .is_directory = true,
    };
    int retcode;
    syscall(1, (uint32_t) &request, (uint32_t) &retcode, 0);

    if (retcode != 0) {
        puts("Error reading directory\n");
        return;
    }

    uint8_t *buffer = (uint8_t *) request.buf;
    uint32_t offset = 0;

    while (offset < request.buffer_size) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer, offset);

        if (entry->rec_len == 0 || entry->inode == 0) {
            break;
        }

        if (entry->rec_len < sizeof(struct EXT2DirectoryEntry)) {
            break;
        }

        if (entry->name_len > 0) {
            char *name = get_entry_name(entry);
            struct FBAttribute attr = {
                .color    = 0x7b,
                .len      = entry->name_len,
                .Atcursor = 1
            };
            syscall(6, (uint32_t) name, (uint32_t) &attr, 0);
            puts(" ");
        }

        offset += entry->rec_len;
    }
    puts("\n");
}

/**
 * @brief Change the working directory by updating the current inode.
 * @param dirname      Target directory name.
 * @param currentnode  Pointer to the current inode value to update.
 */
void cd(char dirname[], int *currentnode){
    struct BlockBuffer bl[2] = {0};
    struct EXT2DriverRequest request = {
        .buf          = bl,
        .name         = dirname,
        .parent_inode = *currentnode,
        .buffer_size  = BLOCK_SIZE * 16,
        .name_len     = strlen(dirname),
        .is_directory = true,
    };
    int retcode;
    syscall(1, (uint32_t) &request, (uint32_t) &retcode, 0);

    if (retcode != 0) {
        puts("Directory not found\n");
        return;
    }

    struct EXT2DirectoryEntry *entry = get_directory_entry(request.buf, 0);
    *currentnode = entry->inode;
}

/**
 * @brief Create a new directory below the current inode.
 * @param dirname     Name of the directory to create.
 * @param currentnode Inode number of the parent directory.
 */
void mkdir(char dirname[], int currentnode){
    struct BlockBuffer bl = {0};
    struct EXT2DriverRequest request = {
        .buf          = &bl,
        .name         = dirname,
        .parent_inode = currentnode,
        .buffer_size  = BLOCK_SIZE,
        .name_len     = strlen(dirname),
        .is_directory = true,
    };
    int retcode;
    syscall(2, (uint32_t) &request, (uint32_t) &retcode, 0);
    if (retcode != 0) {
        puts("Error creating directory\n");
    }
}

/**
 * @brief Recursively search for files matching a name starting from current inode.
 * @param filename    Target filename to match.
 * @param currentnode Inode to begin searching.
 * @param path        Accumulated path prefix (must include trailing slash).
 */
void find(char *filename,int currentnode,char *path){
    struct BlockBuffer bl[2] = {0};
    struct EXT2DriverRequest request = {
        .buf          = bl,
        .name         = ".",
        .parent_inode = currentnode,
        .buffer_size  = BLOCK_SIZE * 16,
        .name_len     = 1,
        .is_directory = true,
    };
    int retcode;
    syscall(1, (uint32_t) &request, (uint32_t) &retcode, 0);

    if (retcode != 0) {
        puts("Error reading directory\n");
        return;
    }

    uint8_t *buffer = (uint8_t *) request.buf;
    uint32_t offset = 0;

    while (offset < request.buffer_size) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer, offset);

        if (entry->rec_len == 0 || entry->inode == 0) {
            break;
        }

        if (entry->rec_len < sizeof(struct EXT2DirectoryEntry)) {
            break;
        }

        if (entry->file_type == EXT2_FT_DIR && entry->name_len > 0) {
            size_t base_len  = strlen(path);
            size_t name_len  = entry->name_len;
            size_t total_len = base_len + name_len + 2;
            char path2[total_len];
            memcpy(path2, path, base_len);
            memcpy(path2 + base_len, get_entry_name(entry), name_len);
            path2[base_len + name_len] = '/';
            path2[base_len + name_len + 1] = '\0';
            find(filename, entry->inode, path2);
        }

        if (entry->name_len > 0) {
            char *name = get_entry_name(entry);
            if (!memcmp(name, filename, entry->name_len) && strlen(filename) == entry->name_len) {
                puts(path);
                struct FBAttribute attr = {
                    .color    = 0x7b,
                    .len      = entry->name_len,
                    .Atcursor = 1
                };
                syscall(6, (uint32_t) name, (uint32_t) &attr, 0);
                puts("\n");
            }
        }

        offset += entry->rec_len;
    }
}

// Helper
/**
 * @brief Convert a string to an integer.
 * @param str Null-terminated string representing an integer.
 * @return The integer value.
 */
int strtoi(char *str) {
    int result = 0;
    int sign = 1;
    int i = 0;

    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }

    while (str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }

    return result * sign;
}

/**
 * @brief Minimal shell main loop handling filesystem and process commands.
 * @return Zero (not expected to exit in normal operation).
 */
int main(void) {
    char buf[999];
    puts("hai\n");
    int currentnode = 1;
    while (1){
        gets(buf);
        if (strncmp(buf, "cat", 3) == 0){
            cat(buf + 4, currentnode);
        } else if (strncmp(buf, "ls", 2) == 0){
            ls(currentnode);
        } else if (strncmp(buf, "cd", 2) == 0){
            cd(buf + 3, &currentnode);
        } else if (strncmp(buf, "mkdir", 5) == 0){
            mkdir(buf + 6, currentnode);
        } else if (strncmp(buf, "find", 4) == 0){
            find(buf + 5, currentnode, "/");
        } else if (strncmp(buf, "ps", 2) == 0){
            syscall(8, 0, 0, 0);
        } else if (strncmp(buf, "kill", 4) == 0){
            syscall(10, (uint32_t) strtoi(buf + 5), 0, 0);
        }
    }
    return 0;
}




#ifndef _FS_SYSCALL_BRIDGE_H
#define _FS_SYSCALL_BRIDGE_H

#include <stdint.h>
#include "header/filesystem/ext2.h"

/**
 * @brief Reads data from the EXT2 filesystem based on the provided request.
 * @param request Pointer to the EXT2 driver request structure containing read parameters.
 * @return Zero on success, or a negative error code on failure.
 */
int32_t fs_syscall_read(struct EXT2DriverRequest *request);


/**
 * @brief Reads directory metadata entries from the EXT2 filesystem.
 * @param request Pointer to the EXT2 driver request structure containing directory read parameters.
 * @return Zero on success, or a negative error code on failure.
 */
int32_t fs_syscall_read_dir(struct EXT2DriverRequest *request);


/**
 * @brief Writes data to the EXT2 filesystem as specified in the request.
 * @param request Pointer to the EXT2 driver request structure containing write parameters.
 * @return Zero on success, or a negative error code on failure.
 */
int32_t fs_syscall_write(struct EXT2DriverRequest *request);


/**
 * @brief Deletes a file or directory from the EXT2 filesystem according to the request.
 * @param request Pointer to the EXT2 driver request structure specifying the target to delete.
 * @return Zero on success, or a negative error code on failure.
 */
int32_t fs_syscall_delete(struct EXT2DriverRequest *request);


/**
 * @brief Renames a file or directory in the EXT2 filesystem as specified in the request.
 * @param request Pointer to the EXT2 driver request structure containing rename details.
 * @return Zero on success, or a negative error code on failure.
 */
int32_t fs_syscall_rename(struct EXT2DriverRequest *request);

#endif

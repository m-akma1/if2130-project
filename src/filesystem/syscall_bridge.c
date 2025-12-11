#include <stdint.h>
#include "header/filesystem/syscall_bridge.h"

int32_t fs_syscall_read(struct EXT2DriverRequest *request) {
    if (request == NULL) {
        return -1;
    }
    return read(*request);
}

int32_t fs_syscall_read_dir(struct EXT2DriverRequest *request) {
    if (request == NULL) {
        return -1;
    }
    return read_directory(request);
}

int32_t fs_syscall_write(struct EXT2DriverRequest *request) {
    if (request == NULL) {
        return -1;
    }
    return write(request);
}

int32_t fs_syscall_delete(struct EXT2DriverRequest *request) {
    if (request == NULL) {
        return -1;
    }
    return delete(*request);
}

int32_t fs_syscall_rename(struct EXT2DriverRequest *request) {
    if (request == NULL) {
        return -1;
    }
    return rename_entry(request);
}

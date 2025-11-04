#include <stdint.h>
#include "../header/filesystem/ext2.h"
#include "stdio.h"
#include "../header/stdlib/string.h"
void cat(char *filename,int currentnode){
    struct BlockBuffer      bl[2]   = {0};
    struct EXT2DriverRequest request = {
        .buf                   = &bl,
        .name                  = filename,
        .parent_inode          = currentnode,
        .buffer_size           = BLOCK_SIZE * 16,
        .name_len =     strlen(filename),
    };
    int32_t retcode=fread((uint32_t) &request);
    if (retcode == 0) {
        puts(request.buf);
    }
}

int main(void) {
    char buf[999];
    puts("hai\n");
    gets(buf);
    if(!memcmp(buf,"cat",3)){
        cat(buf+4,1);
    }

    return 0;
}

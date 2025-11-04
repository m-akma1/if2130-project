#include <stdint.h>
#include "../header/filesystem/ext2.h"
#include "../header/driver/disk.h"
#include "stdio.h"
#include "../header/stdlib/string.h"
#include "syscall.h"
char *get_entry_name(void *entry){
    //strukturnya tuh, [EXT2DirectoryEntry][name][padding], biar ukuran string name tuh bisa berubah ubah, ga statis
    return (char *) entry + sizeof(struct EXT2DirectoryEntry);
}    

struct EXT2DirectoryEntry *get_directory_entry(void *ptr, uint32_t offset){
    return (struct EXT2DirectoryEntry *) ((uint8_t *)ptr +offset);
} 
// → Gets EXT2DirectoryEntry at specific offset in directory block

struct EXT2DirectoryEntry *get_next_directory_entry(struct EXT2DirectoryEntry *entry){
    return (struct EXT2DirectoryEntry *) ((uint8_t *) entry +entry->rec_len);
} 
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
    puts("\n");
}
void ls(int currentnode){
    struct BlockBuffer      bl[2]   = {0};
    struct EXT2DriverRequest request = {
        .buf                   = &bl,
        .name                  = ".",
        .parent_inode          = currentnode,
        .buffer_size           = BLOCK_SIZE * 16,
        .name_len =     1,
        .is_directory=true,
    };
    int retcode;
    syscall(1, (uint32_t) &request, (uint32_t) &retcode, 0);
    
    if (retcode != 0) {
        puts("Error reading directory");
        return;
    }
    
    uint8_t *buffer = (uint8_t *)request.buf;
    uint32_t offset = 0;
    
    while (offset < request.buffer_size) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer, offset);
        
        if (entry->rec_len == 0 || entry->inode == 0) {
            break;
        }
        
        // Safety check: ensure rec_len is reasonable
        if (entry->rec_len < sizeof(struct EXT2DirectoryEntry)) {
            break;
        }
        
        // Print the entry name if it has a valid name length
        if (entry->name_len > 0) {
            char *name = get_entry_name(entry);
            puts(name);
            puts(" \0");
        }
        
        // Move to next entry
        offset += entry->rec_len;
    }
    puts("\n\0");
}
void cd(char dirname[], int *currentnode){
    
    struct BlockBuffer      bl[2]   = {0};
    struct EXT2DriverRequest request = {
        .buf                   = &bl,
        .name                  = dirname,
        .parent_inode          = *currentnode,
        .buffer_size           = BLOCK_SIZE * 16,
        .name_len =     strlen(dirname),
        .is_directory=true,
    };
    int retcode;
    syscall(1, (uint32_t) &request, (uint32_t) &retcode, 0);
    struct EXT2DirectoryEntry *entry = get_directory_entry(request.buf, 0);    
    *currentnode=entry->inode;
}
void mkdir(char dirname[], int currentnode){
    struct BlockBuffer      bl   = {0};
    struct EXT2DriverRequest request = {
        .buf                   = &bl,
        .name                  = dirname,
        .parent_inode          = currentnode,
        .buffer_size           = BLOCK_SIZE,
        .name_len =     strlen(dirname),
        .is_directory=true,
    };
    int retcode;
    syscall(2, (uint32_t) &request, (uint32_t) &retcode, 0);
}
int main(void) {
    char buf[999];
    puts("hai\n");
    int currentnode=1;
    while(1){    
        gets(buf);
        if(!memcmp(buf,"cat",3)){
            cat(buf+4,currentnode);
        }else if(!memcmp(buf,"ls",2)){
            ls(currentnode);
        }else if(!memcmp(buf,"cd",2)){
            cd(buf+3,&currentnode);
        } else if(!memcmp(buf,"mkdir",5)){
            mkdir(buf+6,currentnode);
        }
    }
    return 0;
}

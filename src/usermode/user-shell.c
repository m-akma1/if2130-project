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
            struct FBAttribute yes={
                .color=0x7b,
                .len=entry->name_len,
                .Atcursor=1
            };
            syscall(6, (uint32_t) name,(uint32_t) &yes, 0);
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
void find(char *filename,int currentnode,char *path){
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
    uint32_t offset = 24;
    
    while (offset < request.buffer_size) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer, offset);
        
        if (entry->rec_len == 0 || entry->inode == 0) {
            break;
        }
        
        // Safety check: ensure rec_len is reasonable
        if (entry->rec_len < sizeof(struct EXT2DirectoryEntry)) {
            break;
        }
        if(entry->file_type==EXT2_FT_DIR){
            int size=strlen(path)+entry->name_len +1;
            char path2[size];
            memcpy(path2,path,strlen(path));
            memcpy(path2+strlen(path),get_entry_name(entry),entry->name_len);
            path2[size-1]='/';
            path2[size]=0;
            find(filename,entry->inode,path2);
        }
        
        // Print the entry name if it has a valid name length
        if (entry->name_len > 0) {
            char *name = get_entry_name(entry);
            if(!memcmp(name,filename,strlen(filename))){
                puts(path);
                syscall(6, (uint32_t) name, entry->name_len, 0xF);
                puts(" \n");
            }
        }
        
        // Move to next entry
        offset += entry->rec_len;
    }
}

int string_to_int(char *str) {
    int result = 0;
    int sign = 1;
    int i = 0;
    
    // Handle negative numbers
    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }
    
    // Convert each digit
    while (str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }
    
    return result * sign;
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
        }else if(!memcmp(buf,"find",4)){
            find(buf+5,currentnode,"/");
        } else if(!memcmp(buf,"ps",2)){
            syscall(8,0,0,0);
        } else if(!memcmp(buf,"kill",4)){
            syscall(10,(uint32_t) string_to_int(buf+5),0,0);
        }
        else{
            syscall(9,(uint32_t)currentnode,(uint32_t)buf,0);
        }
    }
    return 0;
}




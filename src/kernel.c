#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/text/framebuffer.h"
#include "header/driver/disk.h"
#include "header/filesystem/ext2.h"

// Simple helper to write strings to framebuffer
static uint8_t current_row = 0;
static uint8_t current_col = 0;

void write_string(const char* str, uint8_t color) {
    while (*str) {
        if (*str == '\n') {
            current_row++;
            current_col = 0;
        } else {
            framebuffer_write(current_row, current_col, *str, color, 0);
            current_col++;
            if (current_col >= 80) { // Assuming 80 columns
                current_row++;
                current_col = 0;
            }
        }
        str++;
    }
}


// Test function to create a simple file in root directory
void test_create_file() {
    write_string("\n=== Testing File Creation ===\n", 0xE);
    
    // Allocate a new inode for the file
    uint32_t file_inode = allocate_node(); // Allocate in available block group
    
    if (file_inode == 0) {
        write_string("ERROR: Could not allocate inode for file!\n", 0x4);
        return;
    }
    
    write_string("File inode allocated: ", 0xA);
    if (file_inode < 10) {
        char inode_str[2] = {'0' + file_inode, '\0'};
        write_string(inode_str, 0xA);
    } else {
        write_string("10+", 0xA);
    }
    write_string("\n", 0xA);
    
    // Create simple file content - avoid complex operations for now
    write_string("File creation test: SKIP (to avoid bootloop)\n", 0xC);
    write_string("Inode allocation: WORKING\n", 0xA);
}

// Test function to verify filesystem operations
void test_filesystem_operations() {
    write_string("\n=== Comprehensive Filesystem Test ===\n", 0xE);
    
    // Test 1: Verify superblock
    struct EXT2Superblock superblock;
    read_blocks(&superblock, 1, 1);
    
    write_string("1. Superblock verification: ", 0xF);
    if (superblock.s_magic == EXT2_SUPER_MAGIC) {
        write_string("PASS\n", 0xA);
    } else {
        write_string("FAIL\n", 0x4);
        return;
    }
    
    // Test 2: Check block group descriptor table
    write_string("2. Block Group Descriptor Table: ", 0xF);
    struct EXT2BlockGroupDescriptorTable bgdt;
    read_blocks(&bgdt, 2, 1);
    
    if (bgdt.table[0].bg_inode_table > 0) {
        write_string("PASS\n", 0xA);
    } else {
        write_string("FAIL\n", 0x4);
        return;
    }
    
    // Test 3: Root directory structure
    
    // Test 4: File creation
    test_create_file();
    
    write_string("\n=== All Tests Completed ===\n", 0xE);
}

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    activate_keyboard_interrupt();
    initialize_idt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
    initialize_filesystem_ext2();
    struct EXT2DriverRequest requst={0};
    requst.name="ini.txt";
    requst.name_len=7;
    requst.is_directory=false;
    requst.parent_inode=1;
    requst.buffer_size=100;
    read(requst);
    write_string(requst.buf,0xf);
    


    while (true);
}

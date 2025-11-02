#include <stdint.h>
#include <stdbool.h>
#include "kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/text/framebuffer.h"
#include "header/paging/paging.h"
#include "header/filesystem/ext2.h"
#include "kernel-entrypoint.h"
#include "header/cpu/interrupt.h"


void kernel_setup(void) {
    // For User Mode
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
    initialize_filesystem_ext2();
    gdt_install_tss();
    set_tss_register();

    // Allocate first 4 MiB virtual memory
    paging_allocate_user_page_frame(&_paging_kernel_page_directory, (uint8_t*) 0);

    // Write shell into memory
    struct EXT2DriverRequest request = {
        .buf                   = (uint8_t*) 0,
        .name                  = "shell",
        .parent_inode          = 1,
        .buffer_size           = 0x100000,
        .name_len              = 5,
    };
    int8_t rc = read(request);
    if (rc != 0) {
        framebuffer_write(0,0,'F',0x0F,0x04);
        framebuffer_write(0,1,'a',0x0F,0x04);
        framebuffer_write(0,2,'i',0x0F,0x04);
        framebuffer_write(0,3,'l',0x0F,0x04);
        framebuffer_write(0,4,' ',0x0F,0x04);
        framebuffer_write(0,5,'t',0x0F,0x04);
        framebuffer_write(0,6,'o',0x0F,0x04);
        framebuffer_write(0,7,' ',0x0F,0x04);
        framebuffer_write(0,8,'r',0x0F,0x04);
        framebuffer_write(0,9,'e',0x0F,0x04);
        framebuffer_write(0,10,'a',0x0F,0x04);
        framebuffer_write(0,11,'d',0x0F,0x04);
        framebuffer_write(0,12,' ',0x0F,0x04);
        framebuffer_write(0,13,'s',0x0F,0x04);
        framebuffer_write(0,14,'h',0x0F,0x04);
        framebuffer_write(0,15,'e',0x0F,0x04); 
        framebuffer_write(0,16,'l',0x0F,0x04);
        framebuffer_write(0,17,'l',0x0F,0x04); 
        while (1) asm volatile("hlt");
    }

    // Set TSS $esp pointer and jump into shell 
    set_tss_kernel_current_stack();
    kernel_execute_user_program((uint8_t*) 0);

    while (true);
}

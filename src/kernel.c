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
#include "header/process/process.h"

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
    // Write shell into memory
    struct EXT2DriverRequest request = {
        .buf                   = (uint8_t*) 0,
        .name                  = "shell",
        .parent_inode          = 1,
        .buffer_size           = 0x100000,
        .name_len              = 5,
    };


    set_tss_kernel_current_stack();
    process_create_user_process(request);
    paging_use_page_directory(_process_list[0].context.page_directory_virtual_addr);
    kernel_execute_user_program((void*) 0x0);


    // paging_allocate_user_page_frame(&_paging_kernel_page_directory, (uint8_t*) 0);


    // // Set TSS $esp pointer and jump into shell 
    // set_tss_kernel_current_stack();
    // kernel_execute_user_program((uint8_t*) 0);

    while (true);
}

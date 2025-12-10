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
#include "header/process/scheduler.h"
void kernel_setup(void) {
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

    scheduler_init();
    process_create_user_process(request);
    scheduler_switch_to_next_process();
}


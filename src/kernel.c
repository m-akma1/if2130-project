#include <stdint.h>
#include <stdbool.h>
#include "kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/text/framebuffer.h"
#include "header/paging/paging.h"
#include "header/filesystem/ext2.h"
#include "header/process/process.h"
#include "header/process/scheduler.h"

/** Maximum bytes copied from EXT2 when loading the initial shell task. */
#define SHELL_BINARY_MAX_SIZE (1 * 1024 * 1024)

/** Parent inode that stores boot-time user programs (root directory). */
#define SHELL_PARENT_ROOT_INODE 1

/** Null-terminated program name looked up on disk during boot. */
#define SHELL_PROGRAM_NAME "shell"

/**
 * @brief Bring the kernel from loader context into the first user task.
 *
 * The boot orchestration performs the following high-level phases:
 * 1. Install descriptor tables (GDT/IDT) and reconfigure the PIC.
 * 2. Reset basic devices (framebuffer, keyboard) and mount the EXT2 volume.
 * 3. Prepare the Task-State Segment so ring transitions can reuse a safe stack.
 * 4. Create the initial user process (the shell) and hand execution to the
 *    scheduler, which context-switches into ring 3.
 */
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
        .buf          = (uint8_t*) 0,
        .name         = SHELL_PROGRAM_NAME,
        .parent_inode = SHELL_PARENT_ROOT_INODE,
        .buffer_size  = SHELL_BINARY_MAX_SIZE,
        .name_len     = sizeof(SHELL_PROGRAM_NAME) - 1,
    };

    set_tss_kernel_current_stack();

    scheduler_init();
    process_create_user_process(request);
    scheduler_switch_to_next_process();
}


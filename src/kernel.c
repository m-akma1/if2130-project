#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/text/framebuffer.h"
#include "header/paging/paging.h"
#include "header/filesystem/ext2.h"

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    uint32_t a;
    uint32_t volatile b = 0x0000BABE;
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

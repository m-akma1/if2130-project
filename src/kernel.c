#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/text/framebuffer.h"
#include "header/paging/paging.h"

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    uint32_t a;
    uint32_t volatile b = 0x0000BABE;
    pic_remap();
    initialize_idt();
    __asm__("mov $0xCAFE0000, %0" : "=r"(a));
    initialize_idt();
    activate_keyboard_interrupt();
    keyboard_state_activate();
    framebuffer_write(2,1,'A',0x0,15);
    framebuffer_clear();
    framebuffer_write(1,1,'A',0x0,11);
    framebuffer_set_cursor(1,2);
    while (true) b += 1;
}

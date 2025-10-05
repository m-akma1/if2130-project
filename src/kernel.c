#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/text/framebuffer.h"

void kernel_setup(void) {
    uint32_t a;
    uint32_t volatile b = 0x0000BABE;
    load_gdt(&_gdt_gdtr);
    initialize_idt();
    __asm__("mov $0xCAFE0000, %0" : "=r"(a));
    framebuffer_write(2,1,'A',0x0,15);
    framebuffer_clear();
    framebuffer_write(1,1,'A',0x0,11);
    framebuffer_set_cursor(1,2);
    while (true) b += 1;
}

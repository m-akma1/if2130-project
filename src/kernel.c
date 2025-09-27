#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/text/framebuffer.h"
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
void kernel_setup(void) {
    uint32_t a;
    uint32_t volatile b = 0x0000BABE;
    __asm__("mov $0xCAFE0000, %0" : "=r"(a));
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    keyboard_state_activate();
    framebuffer_clear();
    framebuffer_set_cursor(1,1);
    int i=1;
    int j=1;
    while (true) {
        char c;
        get_keyboard_buffer(&c);
        if(c){
            framebuffer_write(i,j,c,0x8,0xb);
            j++;
            if(j>80){
                i++;
                j=1;
            }
            framebuffer_set_cursor(i,j);
        }
        b += 1;
    }
}

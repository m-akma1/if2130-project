#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/text/framebuffer.h"
#include "header/stdlib/string.h"
#include "header/cpu/portio.h"

void framebuffer_write(uint8_t row, uint8_t col, char c, uint8_t fg, uint8_t bg) {
    FRAMEBUFFER_MEMORY_OFFSET[(row*80+col)*2]= c;
    FRAMEBUFFER_MEMORY_OFFSET[((row*80+col)*2)+1]=(bg << 4) | (fg & 0x0F);
}
void framebuffer_set_cursor(uint8_t r, uint8_t c){
    uint8_t pos= r*80 + c;
    out(0x3d4,0xf);
    out(0x3d5,pos&0xff);
    out(0x3d4,0xe);
    out(0x3d5,(pos>>8)&0xff);

}
void framebuffer_clear(void) {
    for (int i = 0; i < 80*25; i++)
    {
        FRAMEBUFFER_MEMORY_OFFSET[i*2]= 0x0;
        FRAMEBUFFER_MEMORY_OFFSET[i*2 +1]=0xb7;
    }
    
}

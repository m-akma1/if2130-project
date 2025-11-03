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
    uint16_t pos= r*80 + c;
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
uint16_t get_cursor_position(void) {
    uint16_t pos = 0;

    out(0x3D4, 0x0F); 
    pos |= in(0x3D5);          

    out(0x3D4, 0x0E);
    pos |= ((uint16_t)in(0x3D5)) << 8;  

    return pos;
    }
int get_cursor_x(uint16_t pos){
    return pos%80;
    }
int get_cursor_y(uint16_t pos){
    return pos/80;
    }
void print(char s[]){
    int i=0;
    uint16_t pos=get_cursor_position();
    int x=get_cursor_x(pos);
    int y=get_cursor_y(pos);
    while(s[i]!=0x0){
        if(s[i]=='\n'){
            y++;
            x=0;
            i++;
            framebuffer_set_cursor(y,x);
            pos=get_cursor_position();

        } else{
        framebuffer_write(y,x,s[i],0xf,0x0);
        x++;
        framebuffer_set_cursor(y,x);
        i++;}
    }
}
void puts(char *buf,uint32_t len, uint32_t color){
    uint16_t pos=get_cursor_position();
    int x=get_cursor_x(pos);
    int y=get_cursor_y(pos);    
    for (uint32_t i = 0; i < len; i++)
    {
        if(buf[i]=='\n'){
            y++;
            x=0;
            pos=get_cursor_position();

        } else if(buf[i]==0){
            break;
        }else{
            framebuffer_write(y,x,buf[i],(color>>8)&0xf,color&0xf);
            x++;
        }
    }
    framebuffer_set_cursor(y,x);
}
#include <stdint.h>
#include "../header/stdlib/string.h"
#include "syscall.h"
#include "stdio.h"
char get(){
    char buf=0;
    syscall(7, 0, 0, 0);
    struct FBAttribute yes={
                .color=0x7b,
                .len=1,
                .Atcursor=1
            };
    while (!buf) {
        syscall(4, (uint32_t) &buf, 0, 0);      
        syscall(6, (uint32_t) &buf,(uint32_t) &yes, 0);
    }
    return buf;
}
void gets(char *buf){
    int go=1;
    int i=0;
    while (go) {
        char temp=get();
        if(temp=='\b'){
            buf[i]=0;
            i--;
        }
        else if(temp=='\n'){
            go=0;
        } else if(temp!=0){
            buf[i]=temp;
            i++;
        }
    }
    buf[i]=0;
}
void puts(char *buf){
    struct FBAttribute yes={
        .color=0x7b,
        .len=strlen(buf),
        .Atcursor=1
    };
    syscall(6, (uint32_t) buf,(uint32_t) &yes, 0);
}
int fread(uint32_t request){
    int retcode;
    syscall(0, request, (uint32_t) &retcode, 0);
    return retcode;
}
// void scanf(char *format,...){

//     char temp;
//     int go=1;
//     int i=0;
//     while (go) {
//         syscall(4, (uint32_t) &temp, 0, 0);
//         syscall(6, (uint32_t) &temp, 1, 0xF);
//         if(temp=='\n'){
//             go=0;
//         } else if(temp!=0){
//             buf[i]=temp;
//             i++;
//         }
//     }
//     buf[i]=0;
// }
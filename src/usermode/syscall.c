#include "syscall.h"
#include <stdint.h>

/**
 * @brief Invoke interrupt 0x30 using the supplied register state.
 */
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx)
{
    __asm__ volatile(
        "int $0x30"
        : "+a"(eax), "+b"(ebx), "+c"(ecx), "+d"(edx) 
        :                                               
        : "memory"                   
    );

}
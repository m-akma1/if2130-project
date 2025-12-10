#ifndef USERMODE_SYSCALL_H
#define USERMODE_SYSCALL_H

#include <stdint.h>
#include "../header/cpu/interrupt.h"

/**
 * @brief Thin wrapper for triggering interrupt 0x30 with register arguments.
 * @param eax Value to load into EAX (syscall number, see header/cpu/interrupt.h)
 * @param ebx Value to load into EBX 
 * @param ecx Value to load into ECX
 * @param edx Value to load into EDX
 * 
 * 
 */
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx);

#endif
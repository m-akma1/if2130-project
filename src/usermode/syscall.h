#ifndef USERMODE_SYSCALL_H
#define USERMODE_SYSCALL_H

#include <stdint.h>

/**
 * @brief Thin wrapper for triggering interrupt 0x30 with register arguments.
 */
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx);

#endif
#ifndef USERMODE_STDIO_H
#define USERMODE_STDIO_H

#include <stdint.h>

/**
 * @brief Text-mode framebuffer attributes passed to syscall 6.
 */
struct FBAttribute {
    int color;      /**< Foreground/background attribute byte. */
    int len;        /**< Number of characters to write. */
    int Atcursor;   /**< Whether writing advances the cursor (non-zero). */
};

/**
 * @brief Block until one character is read from stdin.
 */
char get(void);

/**
 * @brief Read a newline-terminated string from stdin into `buf`.
 */
void gets(char *buf);

/**
 * @brief Write a null-terminated string to the framebuffer using syscall 6.
 */
void puts(char *buf);

/**
 * @brief Invoke the filesystem read syscall (EAX=0) with `request`.
 */
int fread(uint32_t request);

#endif
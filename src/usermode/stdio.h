#ifndef USERMODE_STDIO_H
#define USERMODE_STDIO_H

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

/**
 * @brief Text-mode framebuffer attributes passed to syscall 6.
 */
struct FBAttribute {
    int color;      /**< Foreground/background attribute byte. */
    int len;        /**< Number of characters to write. */
    int Atcursor;   /**< Whether writing advances the cursor (non-zero). */
};

/**
 * @brief Write a single character to the framebuffer.
 */
int putchar(int c);

/**
 * @brief Read one character from stdin (echoed by the firmware layer).
 */
int getchar(void);

/**
 * @brief Push back one character so the next getchar() returns it.
 */
int ungetc(int c);

/**
 * @brief Backwards-compatible alias for getchar() returning char.
 */
char get(void);

/**
 * @brief Read a newline-terminated string from stdin into `buf`.
 */
void gets(char *buf);

/**
 * @brief Write a null-terminated string to the framebuffer using syscall 6.
 */
void puts(const char *buf);

/**
 * @brief Formatted printing helpers.
 */
int printf(const char *fmt, ...);
int vprintf(const char *fmt, va_list args);
int snprintf(char *buf, size_t size, const char *fmt, ...);
int vsnprintf(char *buf, size_t size, const char *fmt, va_list args);

/**
 * @brief Formatted input helpers (subset of standard scanf behavior).
 */
int scanf(const char *fmt, ...);
int vscanf(const char *fmt, va_list args);
int sscanf(const char *str, const char *fmt, ...);
int vsscanf(const char *str, const char *fmt, va_list args);

/**
 * @brief Invoke the filesystem read syscall (EAX=0) with `request`.
 */
int fread(uint32_t request);

#endif
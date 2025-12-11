#ifndef USERMODE_STDIO_H
#define USERMODE_STDIO_H

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

#ifndef __STDIO_SSIZE_T_DEFINED
#define __STDIO_SSIZE_T_DEFINED
typedef long ssize_t;
#endif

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
 * @brief Retrieve modifier flags captured with the last getchar() event.
 */
uint16_t get_last_keyboard_modifiers(void);

ssize_t read_line(char *buf, size_t len);
ssize_t getline(char **lineptr, size_t *bufsize);

/**
 * @brief Read a newline-terminated string from stdin into `buf`.
 */
void gets(char *buf);
char *fgets(char *buf, size_t len);
int fputs(const char *buf);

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
int fread_dir(uint32_t request);
int fwrite(uint32_t request);
int fdelete(uint32_t request);
int frename(uint32_t request);

#endif
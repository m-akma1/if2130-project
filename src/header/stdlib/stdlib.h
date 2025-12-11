#ifndef _STDLIB_H
#define _STDLIB_H

#include <stddef.h>
#include <stdbool.h>

#ifdef USERMODE_STDLIB
// Guard for usermode-specific heap functions

/**
 * @brief Allocate memory from the user heap.
 * @param size Number of bytes to allocate.
 * @return Pointer to allocated region or NULL on failure.
 */
void *malloc(size_t size);

/**
 * @brief Release a block previously returned by malloc/calloc/realloc.
 * @param ptr Pointer to block to free.
 */
void free(void *ptr);

/**
 * @brief Allocate zero-initialized memory for an array.
 * @param count Number of elements.
 * @param size Size of each element.
 * @return Pointer to allocated memory or NULL on failure.
 */
void *calloc(size_t count, size_t size);

/**
 * @brief Resize an existing allocation, preserving its contents.
 * @param ptr Pointer to existing block (or NULL to allocate new).
 * @param size New size in bytes (or 0 to free the block).
 * @return Pointer to resized block or NULL on failure.
 */
void *realloc(void *ptr, size_t size);

/**
 * @brief Duplicate a string using the user-mode heap.
 * @param str Source string to copy.
 * @return Newly allocated copy or NULL on allocation failure.
 */
char *strdup(const char *str);

#endif

/**
 * @brief Safe bounded strlen that tolerates NULL pointers.
 * @param str     String to inspect (may be NULL).
 * @param max_len Maximum characters to check.
 * @return Number of characters observed before max_len or null terminator.
 */
size_t strnlen_s(const char *str, size_t max_len);

/**
 * @brief Check if a character is a whitespace character
 * @param c char (int)
 * @return true if it, one of the following: ' ', '\t', '\n', '\r', '\v', '\f'
 */
bool is_space_char(int c);

/**
 * @brief Convert a character to its digit value.
 * @param c char (int)
 * @return the ascii for the digit, or -1 if not a valid digit (0-9, a-z, A-Z)
 */
int char_to_digit(int c);

/**
 * @brief Convert a decimal ASCII string to an integer.
 * @param str Input string (optionally starting with '-').
 * @return Parsed integer value.
 */
int atoi(const char *str);

/**
 * @brief Convert a decimal ASCII string to a floating-point number.
 * @param str Input string (optionally starting with '-'; may include decimal point).
 * @return Parsed double-precision floating-point value.
 */
double atof(const char *str);

/**
 * @brief Convert a decimal ASCII string to a long integer.
 * @param str Input string (optionally starting with '-').
 * @return Parsed long integer value.
 */
long int atol(const char *str);

/**
 * @brief Convert a decimal ASCII string to a long long integer.
 * @param str Input string (optionally starting with '-').
 * @return Parsed long long integer value.
 */
long long int atoll(const char *str);

/**
 * @brief Parse a string as a signed long using the specified base (2-36, or 0 for auto-detect).
 */
long strtol(const char *nptr, char **endptr, int base);

/**
 * @brief Parse a string as an unsigned long using the specified base (2-36, or 0 for auto-detect).
 */
unsigned long strtoul(const char *nptr, char **endptr, int base);

/**
 * @brief Parse a number and ensure the entire string was consumed.
 * @param nptr      Input string.
 * @param base      Base (2-36 or 0 for auto).
 * @param out_value Parsed value when successful.
 * @return true on success, false if the string is invalid or empty.
 */
bool strtol_c(const char *nptr, int base, long *out_value);

/**
 * @brief Absolute value of an integer.
 * @param value integer
 * @return value if positive or 0, -value if negative
 */
int abs(int value);

/**
 * @brief Absolute value of a long integer.
 * @param value long integer.
 * @return value if positive or 0, -value if negative
 */
long labs(long value);

/**
 * @brief Absolute value of a long long integer.
 * @param value long long integer
 * @return value if positive or 0, -value if negative
 */
long long llabs(long long value);

/**
 * @brief Determine whether a path begins at the filesystem root.
 */
bool path_is_absolute(const char *path);

/**
 * @brief Test whether a normalized path refers to exactly "/".
 */
bool path_is_root(const char *path);

/**
 * @brief Return a pointer to the basename portion of a path.
 */
const char *path_basename(const char *path);

/**
 * @brief Copy the directory component of a path into out.
 * @return Length of the directory string, or 0 on failure.
 */
size_t path_dirname(const char *path, char *out, size_t out_size);

/**
 * @brief Normalize a path by resolving '.' and '..' segments.
 * @return Length of the normalized path, or 0 on error.
 */
size_t path_clean(const char *path, char *out, size_t out_size);

/**
 * @brief Join base and segment, normalizing the result.
 * @return true on success, false if buffers are insufficient.
 */
bool path_join(const char *base, const char *segment, char *out, size_t out_size);

#endif
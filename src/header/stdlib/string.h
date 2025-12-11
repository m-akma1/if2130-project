#ifndef _STRING_H
#define _STRING_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/**
 * @brief Sets n bytes of memory area to constant byte value.
 * 
 * @param s Pointer to memory area to set
 * @param c Constant byte value for filling memory area
 * @param n Memory area size in byte 
 * 
 * @return Pointer s
*/
void* memset(void *s, int c, size_t n);

/**
 * @brief Copies n bytes from source to destination.
 * 
 * @param dest Starting location for memory area to set
 * @param src Pointer to source memory
 * @param n Memory area size in byte 
 * 
 * @return Pointer dest
*/
void* memcpy(void* restrict dest, const void* restrict src, size_t n);

/**
 * @brief Compares two memory areas byte by byte.
 * 
 * @param s1 Pointer to first memory area
 * @param s2 Pointer to second memory area
 * @param n Memory area size in byte 
 * 
 * @return Integer as error code, zero for equality, non-zero for inequality
*/
int memcmp(const void *s1, const void *s2, size_t n);

/**
 * @brief Copies n bytes from source to destination, handling overlapping regions.
 * 
 * @param dest Pointer to destination memory
 * @param src Pointer to source memory
 * @param n Memory area size in byte 
 * 
 * @return Pointer dest
*/
void *memmove(void *dest, const void *src, size_t n);

/**
 * @brief Concatenate two strings.
 *
 * @param dest Destination buffer containing base string; must have enough space for result.
 * @param src  Source string to append to dest.
 *
 * @return Pointer to dest.
 */
char *strcat(char *restrict dest, const char *restrict src);

/**
 * @brief Locate first occurrence of character in string.
 *
 * @param str String to scan.
 * @param c   Character to search for (interpreted as unsigned char).
 *
 * @return Pointer to found character or NULL if absent.
 */
char *strchr(const char *str, int c);

/**
 * @brief Compare two strings lexicographically.
 *
 * @param s1 First string.
 * @param s2 Second string.
 *
 * @return Negative, zero, or positive depending on relation of s1 to s2.
 */
int strcmp(const char *s1, const char *s2);

/**
 * @brief Copy source string into destination buffer.
 *
 * @param dest Destination buffer receiving the copy.
 * @param src  Source string to copy.
 *
 * @return Pointer to dest.
 */
char *strcpy(char *restrict dest, const char *restrict src);

/**
 * @brief Compute span until any reject character.
 *
 * @param s        Input string.
 * @param reject   String containing characters to stop at.
 *
 * @return Length of initial segment of s with no reject characters.
 */
size_t strcspn(const char *s, const char *reject);

/**
 * @brief Compute length of string not including null terminator.
 *
 * @param s String to measure.
 *
 * @return Length of s.
 */
size_t strlen(const char *s);

/**
 * @brief Append at most n characters from src to dest.
 *
 * @param dest Destination buffer with existing string.
 * @param src  Source string to append from.
 * @param n    Maximum number of characters to append.
 *
 * @return Pointer to dest.
 */
char *strncat(char *restrict dest, const char *restrict src, size_t n);

/**
 * @brief Compare up to n characters of two strings.
 *
 * @param s1 First string.
 * @param s2 Second string.
 * @param n  Maximum characters to compare.
 *
 * @return Negative, zero, or positive depending on relation of s1 to s2.
 */
int strncmp(const char *s1, const char *s2, size_t n);

/**
 * @brief Copy up to n characters from src to dest.
 *
 * @param dest Destination buffer.
 * @param src  Source string.
 * @param n    Maximum characters to copy.
 *
 * @return Pointer to dest.
 */
char *strncpy(char *restrict dest, const char *restrict src, size_t n);

/**
 * @brief Determine length of string up to n characters.
 *
 * @param s String to inspect.
 * @param n Maximum characters to scan.
 *
 * @return Number of characters before null terminator or n, whichever comes first.
 */
size_t strnlen(const char *s, size_t n);

/**
 * @brief Safe bounded strlen that tolerates NULL pointers.
 * @param s        String to inspect (may be NULL).
 * @param max_len  Maximum characters to check.
 * @return Number of characters observed before max_len or null terminator.
 */
size_t strnlen_s(const char *s, size_t max_len);

/**
 * @brief Locate first occurrence of any accept character.
 *
 * @param s      Input string.
 * @param accept Set of characters to find.
 *
 * @return Pointer to first matching character or NULL if none.
 */
char *strpbrk(const char *s, const char *accept);

/**
 * @brief Locate last occurrence of character in string.
 *
 * @param s String to scan.
 * @param c Character to find (interpreted as unsigned char).
 *
 * @return Pointer to last occurrence or NULL if absent.
 */
char *strrchr(const char *s, int c);

/**
 * @brief Compute length of initial segment consisting only of accept characters.
 *
 * @param s      Input string.
 * @param accept Set of allowed characters.
 *
 * @return Length of initial segment containing only accept chars.
 */
size_t strspn(const char *s, const char *accept);

/**
 * @brief Locate substring needle inside haystack.
 *
 * @param haystack String to search in.
 * @param needle   Substring to find.
 *
 * @return Pointer to first match or NULL if not found.
 */
char *strstr(const char *haystack, const char *needle);

/**
 * @brief Tokenize string using delimiter set.
 *
 * @param str    String to tokenize (NULL to continue previous tokenization).
 * @param delim  Delimiter characters.
 *
 * @return Pointer to next token or NULL if none remain.
 */
char *strtok(char *restrict str, const char *restrict delim);

/**
 * @brief Reentrant version of strtok.
 *
 * @param str    String to tokenize (NULL to continue previous tokenization).
 * @param delim  Delimiter characters.
 * @param state  Pointer to save state between calls.
 *
 * @return Pointer to next token or NULL if none remain.
 */
char *strtok_r(char *restrict str, const char *restrict delim, char **restrict state);


/**
 * @brief Check if a character is a whitespace character
 * @param c char
 * @return true if it's one of the following: ' ', '\t', '\n', '\r', '\v', '\f'
 */
bool isspace(int c);

/**
 * @brief Check if a character is a digit (0-9)
 * @param c char
 * @return true if '0' <= c <= '9'
 */
bool isdigit(int c);

/**
 * @brief Check if a character is an alphabetic letter (a-z, A-Z)
 * @param c char
 * @return true if 'a' <= c <= 'z' or 'A' <= c <= 'Z'
 */
bool isalpha(int c);

/**
 * @brief Convert a character to its digit value.
 * @param c char (int)
 * @return the digit, or -1 if not a valid digit (0-9, a-z , A-Z)
 */
int todigit(int c);

/**
 * @brief Trim leading and trailing whitespace from a string in place.
 * @param str Input string to trim.
 * @return Pointer to trimmed string.
 */
char *strtrim(char *str);

#ifdef USERMODE_STDLIB
/**
 * @brief Duplicate a string using the user-mode heap.
 */
char *strdup(const char *str);
#endif

#endif
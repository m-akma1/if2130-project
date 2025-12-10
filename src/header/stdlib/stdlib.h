#ifndef _STDLIB_H
#define _STDLIB_H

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

#endif
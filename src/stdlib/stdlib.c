#include "../header/stdlib/stdlib.h"

int atoi(const char *str) {
    int result = 0;
    int sign = 1;
    int i = 0;

    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }

    while (str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }

    return result * sign;
}

double atof(const char *str) {
    double result = 0.0;
    double fraction = 0.0;
    int sign = 1;
    int i = 0;
    int decimal_found = 0;
    double decimal_place = 0.1;

    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }

    while (str[i] != '\0') {
        if (str[i] == '.') {
            decimal_found = 1;
            i++;
            continue;
        }

        if (str[i] >= '0' && str[i] <= '9') {
            if (!decimal_found) {
                result = result * 10.0 + (str[i] - '0');
            } else {
                fraction += (str[i] - '0') * decimal_place;
                decimal_place *= 0.1;
            }
        } else {
            break; // Non-numeric character found
        }
        i++;
    }

    return (result + fraction) * sign;
}

long int atol(const char *str) {
    long int result = 0;
    int sign = 1;
    int i = 0;

    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }

    while (str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }

    return result * sign;
}

long long int atoll(const char *str) {
    long long int result = 0;
    int sign = 1;
    int i = 0;

    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }

    while (str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }

    return result * sign;
}

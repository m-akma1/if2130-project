#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../header/stdlib/string.h"
#include "../header/stdlib/stdlib.h"

#define PATH_COMPONENT_LIMIT   64U
#define PATH_JOIN_STACK_BYTES 512U

#ifdef USERMODE_STDLIB

#define HEAP_ALIGNMENT 4U
#define USER_HEAP_LIMIT ((uintptr_t) 0x00400000)

extern uint8_t _linker_user_program_end;

struct HeapBlock {
    size_t size;
    struct HeapBlock *next;
    bool is_free;
};

static struct HeapBlock *heap_head = NULL;
static uintptr_t heap_cursor = 0;

static uintptr_t align_address(uintptr_t addr) {
    uintptr_t mask = HEAP_ALIGNMENT - 1;
    return (addr + mask) & ~mask;
}

static size_t align_size(size_t size) {
    size_t mask = HEAP_ALIGNMENT - 1;
    return (size + mask) & ~mask;
}

static void heap_init(void) {
    if (heap_cursor == 0) {
        heap_cursor = align_address((uintptr_t) &_linker_user_program_end);
    }
}

static struct HeapBlock *find_free_block(size_t size, struct HeapBlock **out_last) {
    struct HeapBlock *prev = NULL;
    struct HeapBlock *curr = heap_head;
    while (curr != NULL) {
        if (curr->is_free && curr->size >= size) {
            if (out_last != NULL) {
                *out_last = prev;
            }
            return curr;
        }
        prev = curr;
        curr = curr->next;
    }
    if (out_last != NULL) {
        *out_last = prev;
    }
    return NULL;
}

static struct HeapBlock *request_space(struct HeapBlock *last, size_t size) {
    heap_init();
    uintptr_t current = align_address(heap_cursor);
    size_t total = sizeof(struct HeapBlock) + size;
    if (current + total > USER_HEAP_LIMIT) {
        return NULL;
    }
    struct HeapBlock *block = (struct HeapBlock *) current;
    block->size = size;
    block->next = NULL;
    block->is_free = false;
    heap_cursor = current + total;
    if (last != NULL) {
        last->next = block;
    } else if (heap_head == NULL) {
        heap_head = block;
    }
    return block;
}

static void split_block(struct HeapBlock *block, size_t size) {
    if (block->size <= size + sizeof(struct HeapBlock) + HEAP_ALIGNMENT) {
        return;
    }
    struct HeapBlock *new_block = (struct HeapBlock *) ((uint8_t *) block + sizeof(struct HeapBlock) + size);
    new_block->size = block->size - size - sizeof(struct HeapBlock);
    new_block->is_free = true;
    new_block->next = block->next;
    block->size = size;
    block->next = new_block;
}

static void coalesce_blocks(void) {
    struct HeapBlock *block = heap_head;
    while (block && block->next) {
        uintptr_t expected = (uintptr_t) block + sizeof(struct HeapBlock) + block->size;
        if (block->is_free && block->next->is_free && expected == (uintptr_t) block->next) {
            block->size += sizeof(struct HeapBlock) + block->next->size;
            block->next = block->next->next;
            continue;
        }
        block = block->next;
    }
}

static struct HeapBlock *payload_to_block(void *ptr) {
    if (ptr == NULL) {
        return NULL;
    }
    return (struct HeapBlock *) ((uint8_t *) ptr - sizeof(struct HeapBlock));
}

void *malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }
    size = align_size(size);
    struct HeapBlock *last = NULL;
    struct HeapBlock *block = find_free_block(size, &last);
    if (block == NULL) {
        block = request_space(last, size);
        if (block == NULL) {
            return NULL;
        }
        if (heap_head == NULL) {
            heap_head = block;
        }
    } else {
        block->is_free = false;
        split_block(block, size);
    }
    return (uint8_t *) block + sizeof(struct HeapBlock);
}

void free(void *ptr) {
    struct HeapBlock *block = payload_to_block(ptr);
    if (block == NULL) {
        return;
    }
    block->is_free = true;
    coalesce_blocks();
}

void *calloc(size_t count, size_t size) {
    if (count == 0 || size == 0) {
        return NULL;
    }
    if (count > SIZE_MAX / size) {
        return NULL;
    }
    size_t total = count * size;
    void *ptr = malloc(total);
    if (ptr != NULL) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void *realloc(void *ptr, size_t size) {
    if (ptr == NULL) {
        return malloc(size);
    }
    if (size == 0) {
        free(ptr);
        return NULL;
    }

    size = align_size(size);
    struct HeapBlock *block = payload_to_block(ptr);
    if (block == NULL) {
        return NULL;
    }

    if (block->size >= size) {
        split_block(block, size);
        return ptr;
    }

    void *new_ptr = malloc(size);
    if (new_ptr == NULL) {
        return NULL;
    }
    size_t copy_size = block->size < size ? block->size : size;
    memcpy(new_ptr, ptr, copy_size);
    free(ptr);
    return new_ptr;
}

char *strdup(const char *str) {
    if (str == NULL) {
        return NULL;
    }
    size_t len = strlen(str) + 1;
    char *dup = malloc(len);
    if (dup == NULL) {
        return NULL;
    }
    memcpy(dup, str, len);
    return dup;
}

// Guard for usermode-specific heap functions

#endif /* USERMODE_STDLIB */

size_t strnlen_s(const char *str, size_t max_len) {
    if (str == NULL) {
        return 0;
    }
    size_t len = 0;
    while (len < max_len && str[len] != '\0') {
        len++;
    }
    return len;
}

bool is_space_char(int c) {
    return c == ' ' 
        || c == '\t' 
        || c == '\n' 
        || c == '\r' 
        || c == '\v' 
        || c == '\f';
}

int char_to_digit(int c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'z') {
        return 10 + (c - 'a');
    }
    if (c >= 'A' && c <= 'Z') {
        return 10 + (c - 'A');
    }
    return -1;
}

long strtol(const char *nptr, char **endptr, int base) {
    const char *s = nptr;
    while (*s && is_space_char(*s)) {
        s++;
    }

    int sign = 1;
    if (*s == '+' || *s == '-') {
        if (*s == '-') {
            sign = -1;
        }
        s++;
    }

    if (base == 0) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            base = 16;
            s += 2;
        } else if (s[0] == '0') {
            base = 8;
        } else {
            base = 10;
        }
    } else if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }

    if (base < 2 || base > 36) {
        if (endptr) {
            *endptr = (char *) nptr;
        }
        return 0;
    }

    const char *digits_start = s;
    long result = 0;
    int digit = char_to_digit(*s);
    while (digit >= 0 && digit < base) {
        result = result * base + digit;
        s++;
        digit = char_to_digit(*s);
    }

    if (endptr != NULL) {
        *endptr = (char *) (s == digits_start ? nptr : s);
    }

    return sign < 0 ? -result : result;
}

unsigned long strtoul(const char *nptr, char **endptr, int base) {
    const char *s = nptr;
    while (*s && is_space_char(*s)) {
        s++;
    }

    int sign = 1;
    if (*s == '+' || *s == '-') {
        if (*s == '-') {
            sign = -1;
        }
        s++;
    }

    if (base == 0) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            base = 16;
            s += 2;
        } else if (s[0] == '0') {
            base = 8;
        } else {
            base = 10;
        }
    } else if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }

    if (base < 2 || base > 36) {
        if (endptr) {
            *endptr = (char *) nptr;
        }
        return 0;
    }

    const char *digits_start = s;
    unsigned long result = 0;
    int digit = char_to_digit(*s);
    while (digit >= 0 && digit < base) {
        result = result * (unsigned long) base + (unsigned long) digit;
        s++;
        digit = char_to_digit(*s);
    }

    if (endptr != NULL) {
        *endptr = (char *) (s == digits_start ? nptr : s);
    }

    if (sign < 0) {
        result = (unsigned long) (-(long) result);
    }
    return result;
}

bool strtol_c(const char *nptr, int base, long *out_value) {
    if (nptr == NULL || out_value == NULL) {
        return false;
    }
    char *end = NULL;
    long value = strtol(nptr, &end, base);
    if (end == nptr || (end != NULL && *end != '\0')) {
        return false;
    }
    *out_value = value;
    return true;
}

int abs(int value) {
    return (value < 0) ? -value : value;
}

long labs(long value) {
    return (value < 0) ? -value : value;
}

long long llabs(long long value) {
    return (value < 0) ? -value : value;
}

int atoi(const char *str) {
    return (int) strtol(str, NULL, 10);
}

double atof(const char *str) {
    double result = 0.0;
    double fraction = 0.0;
    int sign = 1;
    int i = 0;
    bool decimal_found = false;
    double decimal_place = 0.1;

    if (str[0] == '-') {
        sign = -1;
        i = 1;
    }

    while (str[i] != '\0') {
        if (str[i] == '.') {
            decimal_found = true;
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
            break;
        }
        i++;
    }

    return (result + fraction) * sign;
}

long int atol(const char *str) {
    return (long int) strtol(str, NULL, 10);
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

bool path_is_absolute(const char *path) {
    return path != NULL && path[0] == '/';
}

bool path_is_root(const char *path) {
    return path != NULL && path[0] == '/' && path[1] == '\0';
}

const char *path_basename(const char *path) {
    if (path == NULL) {
        return NULL;
    }
    const char *end = path + strlen(path);
    while (end > path && end[-1] == '/') {
        end--;
    }
    if (end == path) {
        return path;
    }
    const char *start = end;
    while (start > path && start[-1] != '/') {
        start--;
    }
    return start;
}

size_t path_dirname(const char *path, char *out, size_t out_size) {
    if (path == NULL || out == NULL || out_size == 0) {
        return 0;
    }

    size_t len = strlen(path);
    while (len > 1 && path[len - 1] == '/') {
        len--;
    }
    if (len == 0) {
        if (out_size < 2) {
            return 0;
        }
        out[0] = '.';
        out[1] = '\0';
        return 1;
    }

    size_t slash = len;
    while (slash > 0 && path[slash - 1] != '/') {
        slash--;
    }

    if (slash == 0) {
        if (out_size < 2) {
            return 0;
        }
        out[0] = '.';
        out[1] = '\0';
        return 1;
    }

    while (slash > 1 && path[slash - 1] == '/') {
        slash--;
    }

    if (slash >= out_size) {
        return 0;
    }

    memcpy(out, path, slash);
    out[slash] = '\0';
    return slash;
}

size_t path_clean(const char *path, char *out, size_t out_size) {
    if (path == NULL || out == NULL || out_size == 0) {
        return 0;
    }

    size_t len = 0;
    bool is_abs = path_is_absolute(path);
    size_t component_base[PATH_COMPONENT_LIMIT];
    bool component_is_up[PATH_COMPONENT_LIMIT];
    size_t depth = 0;

    if (is_abs) {
        if (out_size < 2) {
            return 0;
        }
        out[len++] = '/';
        out[len] = '\0';
    } else {
        out[0] = '\0';
    }

    const char *cursor = path;
    while (*cursor != '\0') {
        while (*cursor == '/') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }

        const char *segment_start = cursor;
        while (*cursor != '\0' && *cursor != '/') {
            cursor++;
        }
        size_t segment_len = (size_t) (cursor - segment_start);
        if (segment_len == 0) {
            continue;
        }

        if (segment_len == 1 && segment_start[0] == '.') {
            continue;
        }

        if (segment_len == 2 && segment_start[0] == '.' && segment_start[1] == '.') {
            if (depth > 0 && !component_is_up[depth - 1]) {
                depth--;
                len = component_base[depth];
                out[len] = '\0';
                if (len == 0 && is_abs && out_size > 1) {
                    out[len++] = '/';
                    out[len] = '\0';
                }
            } else if (!is_abs) {
                if (depth >= PATH_COMPONENT_LIMIT) {
                    return 0;
                }
                size_t len_before = len;
                if (len > 0 && out[len - 1] != '/') {
                    if (len + 1 >= out_size) {
                        return 0;
                    }
                    out[len++] = '/';
                }
                if (len + 2 >= out_size) {
                    return 0;
                }
                out[len++] = '.';
                out[len++] = '.';
                out[len] = '\0';
                component_base[depth] = len_before;
                component_is_up[depth] = true;
                depth++;
            }
            continue;
        }

        if (depth >= PATH_COMPONENT_LIMIT) {
            return 0;
        }

        size_t len_before = len;
        if (len > 0 && out[len - 1] != '/') {
            if (len + 1 >= out_size) {
                return 0;
            }
            out[len++] = '/';
        }
        if (len + segment_len >= out_size) {
            return 0;
        }
        memcpy(out + len, segment_start, segment_len);
        len += segment_len;
        out[len] = '\0';

        component_base[depth] = len_before;
        component_is_up[depth] = false;
        depth++;
    }

    if (len == 0) {
        if (is_abs) {
            if (out_size < 2) {
                return 0;
            }
            out[0] = '/';
            out[1] = '\0';
            len = 1;
        } else {
            if (out_size < 2) {
                return 0;
            }
            out[0] = '.';
            out[1] = '\0';
            len = 1;
        }
    }

    return len;
}

bool path_join(const char *base, const char *segment, char *out, size_t out_size) {
    if (segment == NULL || out == NULL || out_size == 0) {
        return false;
    }

    if (segment[0] == '\0') {
        if (base == NULL) {
            return false;
        }
        return path_clean(base, out, out_size) > 0;
    }

    if (path_is_absolute(segment) || base == NULL || base[0] == '\0') {
        return path_clean(segment, out, out_size) > 0;
    }

    size_t base_len = strlen(base);
    size_t seg_len = strlen(segment);
    size_t needed = base_len + 1 + seg_len + 1;

    char stack_buf[PATH_JOIN_STACK_BYTES];
    char *scratch = stack_buf;
#ifdef USERMODE_STDLIB
    char *heap_buf = NULL;
#endif

    if (needed > sizeof(stack_buf)) {
#ifdef USERMODE_STDLIB
        heap_buf = malloc(needed);
        if (heap_buf == NULL) {
            return false;
        }
        scratch = heap_buf;
#else
        return false;
#endif
    }

    size_t cursor = 0;
    memcpy(scratch, base, base_len);
    cursor = base_len;
    if (cursor > 0 && scratch[cursor - 1] == '/') {
        while (cursor > 1 && scratch[cursor - 1] == '/' && scratch[cursor - 2] == '/') {
            cursor--;
        }
    }
    if (cursor == 0 || scratch[cursor - 1] != '/') {
        scratch[cursor++] = '/';
    }
    memcpy(scratch + cursor, segment, seg_len);
    cursor += seg_len;
    scratch[cursor] = '\0';

    size_t result = path_clean(scratch, out, out_size);

#ifdef USERMODE_STDLIB
    if (heap_buf != NULL) {
        free(heap_buf);
    }
#endif

    return result > 0;
}

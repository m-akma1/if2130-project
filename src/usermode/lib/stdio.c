#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../../header/cpu/interrupt.h"
#include "../syscall.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#define STDIO_DEFAULT_COLOR 0xF
#define STDIO_EOF          (-1)
#define STDIO_SCANF_MAX_WIDTH 0x7FFFFFFF

struct PrintState {
    void (*emit)(char ch, void *ctx);
    void *ctx;
    int count;
};

struct ScanSource {
    int (*get)(void *ctx);
    void (*unget)(int ch, void *ctx);
    void *ctx;
    bool saw_eof;
};

struct BufferSink {
    char *buf;
    size_t size;
    size_t produced;
};

struct StdoutSink {
    char staging[128];
    size_t used;
};

struct StringScanCtx {
    const char *str;
    size_t idx;
};

static int stdin_unget_char = STDIO_EOF;
static uint16_t last_keyboard_modifiers = 0;

static void framebuffer_write(const char *buf, size_t len);
static void stdout_sink_emit(char ch, void *ctx);
static void buffer_sink_emit(char ch, void *ctx);
static void flush_stdout_sink(struct StdoutSink *sink);
static void emit_char(struct PrintState *state, char ch);
static void emit_repeat(struct PrintState *state, char ch, int count);
static void format_string(struct PrintState *state, const char *str, int width, int precision, bool left_align);
static void format_char(struct PrintState *state, char c, int width, bool left_align);
static void format_integer(struct PrintState *state, uint32_t value, bool negative, unsigned base,
                           bool uppercase, bool left_align, bool force_sign, bool space_sign,
                           bool alt_form, bool precision_specified, int precision, int width,
                           bool zero_pad);
static void format_pointer(struct PrintState *state, uint32_t value, int width, bool left_align);
static int vformat(struct PrintState *state, const char *fmt, va_list args);

static char keyboard_read_char(void);
static bool should_echo(char ch);
static int digit_value(int c);
static void consume_input_whitespace(struct ScanSource *source);
static int source_get(struct ScanSource *source);
static void source_unget(struct ScanSource *source, int ch);

enum ScanNumberResult {
    SCAN_OK,
    SCAN_INPUT_MISMATCH,
    SCAN_EOF_REACHED
};

static enum ScanNumberResult scan_signed(struct ScanSource *source, int base, int width, int32_t *out_value);
static enum ScanNumberResult scan_unsigned(struct ScanSource *source, int base, int width, bool allow_prefix,
                                           uint32_t *out_value);
static int vscan(struct ScanSource *source, const char *fmt, va_list args);
static int stdin_stream_get(void *ctx);
static void stdin_stream_unget(int ch, void *ctx);
static int string_stream_get(void *ctx);
static void string_stream_unget(int ch, void *ctx);

static void framebuffer_write(const char *buf, size_t len) {
    if (buf == NULL || len == 0) {
        return;
    }
    struct FBAttribute attr = {
        .color    = STDIO_DEFAULT_COLOR,
        .len      = (int) len,
        .Atcursor = 1,
    };
    syscall(SYSCALL_FRAMEBUFFER_PUTS, (uint32_t) buf, (uint32_t) &attr, 0);
}

static void flush_stdout_sink(struct StdoutSink *sink) {
    if (sink->used == 0) {
        return;
    }
    framebuffer_write(sink->staging, sink->used);
    sink->used = 0;
}

static void stdout_sink_emit(char ch, void *ctx) {
    struct StdoutSink *sink = ctx;
    sink->staging[sink->used++] = ch;
    if (sink->used == sizeof(sink->staging)) {
        flush_stdout_sink(sink);
    }
}

static void buffer_sink_emit(char ch, void *ctx) {
    struct BufferSink *sink = ctx;
    if (sink->size > 0 && sink->produced < sink->size - 1) {
        sink->buf[sink->produced] = ch;
    }
    sink->produced++;
}

static void emit_char(struct PrintState *state, char ch) {
    state->emit(ch, state->ctx);
    state->count++;
}

static void emit_repeat(struct PrintState *state, char ch, int count) {
    for (int i = 0; i < count; i++) {
        emit_char(state, ch);
    }
}

static void format_string(struct PrintState *state, const char *str, int width, int precision, bool left_align) {
    if (str == NULL) {
        str = "(null)";
    }

    size_t len = strlen(str);
    if (precision >= 0 && (size_t) precision < len) {
        len = (size_t) precision;
    }

    int padding = 0;
    if (width > (int) len) {
        padding = width - (int) len;
    }

    if (!left_align) {
        emit_repeat(state, ' ', padding);
    }
    for (size_t i = 0; i < len; i++) {
        emit_char(state, str[i]);
    }
    if (left_align) {
        emit_repeat(state, ' ', padding);
    }
}

static void format_char(struct PrintState *state, char c, int width, bool left_align) {
    int padding = (width > 1) ? width - 1 : 0;
    if (!left_align) {
        emit_repeat(state, ' ', padding);
    }
    emit_char(state, c);
    if (left_align) {
        emit_repeat(state, ' ', padding);
    }
}

static void format_integer(struct PrintState *state, uint32_t value, bool negative, unsigned base,
                           bool uppercase, bool left_align, bool force_sign, bool space_sign,
                           bool alt_form, bool precision_specified, int precision, int width,
                           bool zero_pad) {
    char buffer[32];
    const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    uint32_t original = value;
    size_t len = 0;

    if (value == 0) {
        buffer[len++] = '0';
    } else {
        while (value > 0 && len < sizeof(buffer)) {
            buffer[len++] = digits[value % base];
            value /= base;
        }
    }

    if (precision_specified && precision == 0 && original == 0) {
        len = 0;
    }

    if (alt_form && base == 8 && len == 0) {
        buffer[len++] = '0';
    }

    char prefix[3];
    size_t prefix_len = 0;
    if (negative) {
        prefix[prefix_len++] = '-';
    } else if (force_sign) {
        prefix[prefix_len++] = '+';
    } else if (space_sign) {
        prefix[prefix_len++] = ' ';
    }

    if (alt_form && base == 16 && original != 0) {
        prefix[prefix_len++] = '0';
        prefix[prefix_len++] = uppercase ? 'X' : 'x';
    }

    size_t zero_count = 0;
    if (precision_specified && precision > (int) len) {
        zero_count = (size_t) (precision - (int) len);
    }

    size_t total = prefix_len + zero_count + len;
    int padding = 0;
    if (width > (int) total) {
        padding = width - (int) total;
    }

    if (!precision_specified && zero_pad && !left_align) {
        zero_count += padding;
        padding = 0;
    }

    if (!left_align && padding > 0) {
        emit_repeat(state, ' ', padding);
    }

    for (size_t i = 0; i < prefix_len; i++) {
        emit_char(state, prefix[i]);
    }

    emit_repeat(state, '0', (int) zero_count);

    while (len > 0) {
        emit_char(state, buffer[--len]);
    }

    if (left_align && padding > 0) {
        emit_repeat(state, ' ', padding);
    }
}

static void format_pointer(struct PrintState *state, uint32_t value, int width, bool left_align) {
    static const char digits[] = "0123456789abcdef";
    char buffer[11];
    buffer[0] = '0';
    buffer[1] = 'x';
    for (int i = 0; i < 8; i++) {
        uint8_t nybble = (value >> (4 * (7 - i))) & 0xF;
        buffer[2 + i] = digits[nybble];
    }
    buffer[10] = '\0';
    format_string(state, buffer, width, -1, left_align);
}

static int vformat(struct PrintState *state, const char *fmt, va_list args) {
    while (*fmt) {
        if (*fmt != '%') {
            emit_char(state, *fmt++);
            continue;
        }

        fmt++; // skip '%'
        bool left_align = false;
        bool force_sign = false;
        bool space_sign = false;
        bool alt_form = false;
        bool zero_pad = false;
        bool parsing_flags = true;

        while (parsing_flags) {
            switch (*fmt) {
                case '-': left_align = true; fmt++; break;
                case '+': force_sign = true; fmt++; break;
                case ' ': space_sign = true; fmt++; break;
                case '#': alt_form = true; fmt++; break;
                case '0': zero_pad = true; fmt++; break;
                default: parsing_flags = false; break;
            }
        }

        int width = -1;
        if (*fmt >= '0' && *fmt <= '9') {
            width = 0;
            while (*fmt >= '0' && *fmt <= '9') {
                width = width * 10 + (*fmt - '0');
                fmt++;
            }
        }

        int precision = -1;
        bool precision_specified = false;
        if (*fmt == '.') {
            fmt++;
            precision_specified = true;
            precision = 0;
            while (*fmt >= '0' && *fmt <= '9') {
                precision = precision * 10 + (*fmt - '0');
                fmt++;
            }
        }

        bool long_length = false;
        if (*fmt == 'l') {
            fmt++;
            if (*fmt == 'l') {
                fmt++;
            }
            long_length = true;
        }

        char spec = *fmt ? *fmt++ : '\0';
        if (spec == '\0') {
            break;
        }

        switch (spec) {
            case 'c': {
                int value = va_arg(args, int);
                format_char(state, (char) value, width, left_align);
                break;
            }
            case 's': {
                const char *str = va_arg(args, const char *);
                format_string(state, str, width, precision_specified ? precision : -1, left_align);
                break;
            }
            case 'd':
            case 'i': {
                long value = long_length ? va_arg(args, long) : va_arg(args, int);
                bool neg = value < 0;
                uint32_t magnitude = (uint32_t) value;
                if (neg) {
                    magnitude = 0u - magnitude;
                }
                format_integer(state, magnitude, neg, 10, false, left_align, force_sign, space_sign,
                               alt_form, precision_specified, precision, width, zero_pad);
                break;
            }
            case 'u':
            case 'x':
            case 'X': {
                unsigned long value = long_length ? va_arg(args, unsigned long)
                                                  : va_arg(args, unsigned int);
                uint32_t magnitude = (uint32_t) value;
                unsigned base = (spec == 'u') ? 10 : 16;
                bool uppercase = (spec == 'X');
                format_integer(state, magnitude, false, base, uppercase, left_align, false, false,
                               alt_form, precision_specified, precision, width, zero_pad);
                break;
            }
            case 'p': {
                uint32_t ptr = (uint32_t) va_arg(args, void *);
                format_pointer(state, ptr, width, left_align);
                break;
            }
            case '%': {
                emit_char(state, '%');
                break;
            }
            default:
                // Unsupported specifier, echo it verbatim to avoid silent failure
                emit_char(state, '%');
                emit_char(state, spec);
                break;
        }
    }
    return state->count;
}

static bool should_echo(char ch) {
    unsigned char value = (unsigned char) ch;
    if (value >= 0x80) {
        return false;
    }
    if ((value >= 0x20 && value <= 0x7E) || ch == '\n' || ch == '\r' || ch == '\t') {
        return true;
    }
    return ch == '\b';
}

static char keyboard_read_char(void) {
    char ch = 0;
    uint16_t modifiers = 0;
    syscall(SYSCALL_KEYBOARD_ACTIVATE, 0, 0, 0);
    while (!ch) {
        syscall(SYSCALL_KEYBOARD_BUFFER, (uint32_t) &ch, (uint32_t) &modifiers, 0);
    }
    last_keyboard_modifiers = modifiers;
    if (should_echo(ch)) {
        putchar(ch);
    }
    return ch;
}

uint16_t get_last_keyboard_modifiers(void) {
    return last_keyboard_modifiers;
}

static int digit_value(int c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return 10 + (c - 'a');
    }
    if (c >= 'A' && c <= 'F') {
        return 10 + (c - 'A');
    }
    return -1;
}

static void consume_input_whitespace(struct ScanSource *source) {
    int ch;
    do {
        ch = source_get(source);
    } while (ch != STDIO_EOF && isspace(ch));
    if (ch != STDIO_EOF) {
        source_unget(source, ch);
    }
}

static int source_get(struct ScanSource *source) {
    int ch = source->get(source->ctx);
    if (ch == STDIO_EOF) {
        source->saw_eof = true;
    }
    return ch;
}

static void source_unget(struct ScanSource *source, int ch) {
    if (ch == STDIO_EOF) {
        return;
    }
    source->unget(ch, source->ctx);
}

static enum ScanNumberResult scan_unsigned(struct ScanSource *source, int base, int width, bool allow_prefix,
                                           uint32_t *out_value) {
    if (width < 0) {
        width = STDIO_SCANF_MAX_WIDTH;
    }

    bool hit_eof = false;

    if (allow_prefix) {
        int first = source_get(source);
        if (first == STDIO_EOF) {
            return SCAN_EOF_REACHED;
        }
        if (first == '0') {
            int second = source_get(source);
            if (second == STDIO_EOF) {
                source_unget(source, first);
                hit_eof = true;
            } else if (second == 'x' || second == 'X') {
                width -= 2;
                if (width < 0) {
                    width = 0;
                }
            } else {
                source_unget(source, second);
                source_unget(source, first);
            }
        } else {
            source_unget(source, first);
        }
    }

    uint32_t value = 0;
    bool has_digit = false;

    while (width > 0) {
        int ch = source_get(source);
        if (ch == STDIO_EOF) {
            hit_eof = true;
            break;
        }
        int digit = digit_value(ch);
        if (digit < 0 || digit >= base) {
            source_unget(source, ch);
            break;
        }
        value = value * (uint32_t) base + (uint32_t) digit;
        has_digit = true;
        width--;
    }

    if (!has_digit) {
        return hit_eof ? SCAN_EOF_REACHED : SCAN_INPUT_MISMATCH;
    }

    *out_value = value;
    return SCAN_OK;
}

static enum ScanNumberResult scan_signed(struct ScanSource *source, int base, int width, int32_t *out_value) {
    if (width < 0) {
        width = STDIO_SCANF_MAX_WIDTH;
    }

    int sign = 1;
    int ch = source_get(source);
    if (ch == '+' || ch == '-') {
        if (ch == '-') {
            sign = -1;
        }
        width--;
    } else {
        source_unget(source, ch);
    }

    uint32_t magnitude = 0;
    enum ScanNumberResult res = scan_unsigned(source, base, width, false, &magnitude);
    if (res != SCAN_OK) {
        return res;
    }

    *out_value = (sign == -1) ? -(int32_t) magnitude : (int32_t) magnitude;
    return SCAN_OK;
}

static int vscan(struct ScanSource *source, const char *fmt, va_list args) {
    int assigned = 0;

    while (*fmt) {
        if (isspace((unsigned char) *fmt)) {
            consume_input_whitespace(source);
            fmt++;
            continue;
        }

        if (*fmt != '%') {
            int ch = source_get(source);
            if (ch == STDIO_EOF) {
                return (assigned == 0) ? STDIO_EOF : assigned;
            }
            if (ch != (unsigned char) *fmt) {
                source_unget(source, ch);
                return assigned;
            }
            fmt++;
            continue;
        }

        fmt++; // skip '%'
        if (*fmt == '%') {
            int ch = source_get(source);
            if (ch == STDIO_EOF) {
                return (assigned == 0) ? STDIO_EOF : assigned;
            }
            if (ch != '%') {
                source_unget(source, ch);
                return assigned;
            }
            fmt++;
            continue;
        }

        bool suppress = false;
        if (*fmt == '*') {
            suppress = true;
            fmt++;
        }

        int width = -1;
        if (isdigit((unsigned char) *fmt)) {
            width = 0;
            while (isdigit((unsigned char) *fmt)) {
                width = width * 10 + (*fmt - '0');
                fmt++;
            }
        }

        char spec = *fmt ? *fmt++ : '\0';
        if (spec == '\0') {
            break;
        }

        switch (spec) {
            case 'c': {
                int needed = (width < 0) ? 1 : width;
                char *dest = suppress ? NULL : va_arg(args, char *);
                for (int i = 0; i < needed; i++) {
                    int ch = source_get(source);
                    if (ch == STDIO_EOF) {
                        return (assigned == 0 && i == 0) ? STDIO_EOF : assigned;
                    }
                    if (!suppress && dest) {
                        dest[i] = (char) ch;
                    }
                }
                if (!suppress) {
                    assigned++;
                }
                break;
            }
            case 's': {
                consume_input_whitespace(source);
                int limit = (width < 0) ? STDIO_SCANF_MAX_WIDTH : width;
                char *dest = suppress ? NULL : va_arg(args, char *);
                int read_count = 0;
                bool hit_eof = false;
                while (limit > 0) {
                    int ch = source_get(source);
                    if (ch == STDIO_EOF || isspace(ch)) {
                        if (ch == STDIO_EOF) {
                            hit_eof = true;
                        } else {
                            source_unget(source, ch);
                        }
                        break;
                    }
                    if (!suppress && dest) {
                        dest[read_count] = (char) ch;
                    }
                    read_count++;
                    limit--;
                }
                if (read_count == 0) {
                    if (hit_eof && assigned == 0) {
                        return STDIO_EOF;
                    }
                    return assigned;
                }
                if (!suppress && dest) {
                    dest[read_count] = '\0';
                    assigned++;
                }
                break;
            }
            case 'd': {
                consume_input_whitespace(source);
                int32_t value = 0;
                enum ScanNumberResult res = scan_signed(source, 10, width, &value);
                if (res != SCAN_OK) {
                    return (res == SCAN_EOF_REACHED && assigned == 0) ? STDIO_EOF : assigned;
                }
                if (!suppress) {
                    int *dest = va_arg(args, int *);
                    *dest = (int) value;
                    assigned++;
                }
                break;
            }
            case 'u':
            case 'x': {
                consume_input_whitespace(source);
                int base = (spec == 'u') ? 10 : 16;
                bool allow_prefix = (spec == 'x');
                uint32_t value = 0;
                enum ScanNumberResult res = scan_unsigned(source, base, width, allow_prefix, &value);
                if (res != SCAN_OK) {
                    return (res == SCAN_EOF_REACHED && assigned == 0) ? STDIO_EOF : assigned;
                }
                if (!suppress) {
                    unsigned int *dest = va_arg(args, unsigned int *);
                    *dest = (unsigned int) value;
                    assigned++;
                }
                break;
            }
            default:
                // Unsupported specifier, stop processing
                return assigned;
        }
    }

    return assigned;
}

static int stdin_stream_get(void *ctx) {
    (void) ctx;
    return getchar();
}

static void stdin_stream_unget(int ch, void *ctx) {
    (void) ctx;
    if (ch != STDIO_EOF) {
        ungetc(ch);
    }
}

static int string_stream_get(void *ctx) {
    struct StringScanCtx *s = ctx;
    char ch = s->str[s->idx];
    if (ch == '\0') {
        return STDIO_EOF;
    }
    s->idx++;
    return (unsigned char) ch;
}

static void string_stream_unget(int ch, void *ctx) {
    struct StringScanCtx *s = ctx;
    if (ch == STDIO_EOF) {
        return;
    }
    if (s->idx > 0) {
        s->idx--;
    }
}

int putchar(int c) {
    char ch = (char) c;
    syscall(SYSCALL_PUTCHAR, (uint32_t) (uint8_t) ch, 0, 0);
    return (unsigned char) ch;
}

int getchar(void) {
    if (stdin_unget_char != STDIO_EOF) {
        int ch = stdin_unget_char;
        stdin_unget_char = STDIO_EOF;
        return ch;
    }
    return (unsigned char) keyboard_read_char();
}

int ungetc(int c) {
    stdin_unget_char = (c == STDIO_EOF) ? STDIO_EOF : (c & 0xFF);
    return stdin_unget_char;
}

char get(void) {
    return (char) getchar();
}

ssize_t read_line(char *buf, size_t len) {
    if (buf == NULL || len == 0) {
        return -1;
    }

    size_t idx = 0;
    bool saw_data = false;
    while (1) {
        int ch = getchar();
        if (ch == STDIO_EOF) {
            if (!saw_data) {
                buf[0] = '\0';
                return -1;
            }
            break;
        }
        if (ch == '\n') {
            break;
        }
        if (ch == '\r') {
            continue;
        }
        if (ch == '\b' || ch == 0x7F) {
            if (idx > 0) {
                idx--;
            }
            continue;
        }
        saw_data = true;
        if (idx + 1 < len) {
            buf[idx++] = (char) ch;
        }
    }
    buf[idx] = '\0';
    return (ssize_t) idx;
}

ssize_t getline(char **lineptr, size_t *bufsize) {
    if (lineptr == NULL || bufsize == NULL) {
        return -1;
    }

    if (*lineptr == NULL || *bufsize == 0) {
        size_t initial = 64;
        char *buffer = malloc(initial);
        if (buffer == NULL) {
            return -1;
        }
        *lineptr = buffer;
        *bufsize = initial;
    }

    size_t len = 0;
    while (1) {
        int ch = getchar();
        if (ch == STDIO_EOF) {
            if (len == 0) {
                (*lineptr)[0] = '\0';
                return -1;
            }
            break;
        }
        if (ch == '\r') {
            continue;
        }
        if (ch == '\b' || ch == 0x7F) {
            if (len > 0) {
                len--;
            }
            continue;
        }

        if (len + 1 >= *bufsize) {
            size_t new_size = (*bufsize < 64) ? 64 : (*bufsize * 2);
            while (new_size <= len + 1) {
                new_size *= 2;
            }
            char *resized = realloc(*lineptr, new_size);
            if (resized == NULL) {
                return -1;
            }
            *lineptr = resized;
            *bufsize = new_size;
        }

        (*lineptr)[len++] = (char) ch;
        if (ch == '\n') {
            break;
        }
    }

    (*lineptr)[len] = '\0';
    return (ssize_t) len;
}

void gets(char *buf) {
    if (buf == NULL) {
        return;
    }
    read_line(buf, SIZE_MAX);
}

char *fgets(char *buf, size_t len) {
    if (buf == NULL || len == 0) {
        return NULL;
    }
    ssize_t read = read_line(buf, len);
    if (read < 0) {
        return NULL;
    }
    return buf;
}

int fputs(const char *buf) {
    if (buf == NULL) {
        return -1;
    }
    framebuffer_write(buf, strlen(buf));
    return 0;
}

void puts(const char *buf) {
    (void) fputs(buf);
}

int printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vprintf(fmt, args);
    va_end(args);
    return result;
}

int vprintf(const char *fmt, va_list args) {
    struct StdoutSink sink = { .used = 0 };
    struct PrintState state = {
        .emit  = stdout_sink_emit,
        .ctx   = &sink,
        .count = 0,
    };
    int written = vformat(&state, fmt, args);
    flush_stdout_sink(&sink);
    return written;
}

int snprintf(char *buf, size_t size, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vsnprintf(buf, size, fmt, args);
    va_end(args);
    return result;
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args) {
    struct BufferSink sink = {
        .buf      = buf,
        .size     = size,
        .produced = 0,
    };
    struct PrintState state = {
        .emit  = buffer_sink_emit,
        .ctx   = &sink,
        .count = 0,
    };
    va_list copy;
    va_copy(copy, args);
    int written = vformat(&state, fmt, copy);
    va_end(copy);

    if (size > 0) {
        size_t term_index = (sink.produced < size - 1) ? sink.produced : (size - 1);
        buf[term_index] = '\0';
    }
    return written;
}

int scanf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vscanf(fmt, args);
    va_end(args);
    return result;
}

int vscanf(const char *fmt, va_list args) {
    struct ScanSource source = {
        .get     = stdin_stream_get,
        .unget   = stdin_stream_unget,
        .ctx     = NULL,
        .saw_eof = false,
    };
    return vscan(&source, fmt, args);
}

int sscanf(const char *str, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vsscanf(str, fmt, args);
    va_end(args);
    return result;
}

int vsscanf(const char *str, const char *fmt, va_list args) {
    struct StringScanCtx ctx = {
        .str = str ? str : "",
        .idx = 0,
    };
    struct ScanSource source = {
        .get     = string_stream_get,
        .unget   = string_stream_unget,
        .ctx     = &ctx,
        .saw_eof = false,
    };
    return vscan(&source, fmt, args);
}

int fread(uint32_t request) {
    int retcode;
    syscall(SYSCALL_FS_READ, request, (uint32_t) &retcode, 0);
    return retcode;
}

int fread_dir(uint32_t request) {
    int retcode;
    syscall(SYSCALL_FS_READ_DIR, request, (uint32_t) &retcode, 0);
    return retcode;
}

int fwrite(uint32_t request) {
    int retcode;
    syscall(SYSCALL_FS_WRITE, request, (uint32_t) &retcode, 0);
    return retcode;
}

int fdelete(uint32_t request) {
    int retcode;
    syscall(SYSCALL_FS_DELETE, request, (uint32_t) &retcode, 0);
    return retcode;
}

int frename(uint32_t request) {
    int retcode;
    syscall(SYSCALL_FS_RENAME, request, (uint32_t) &retcode, 0);
    return retcode;
}
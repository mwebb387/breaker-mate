#include "log/log.h"

#include <stdarg.h>
#include <stdio.h>

#include "pico/stdio.h"

static void log_write(const char *level, const char *format, va_list args) {
    (void)printf("[%s] ", level);
    (void)vprintf(format, args);
    (void)putchar('\n');
    (void)stdio_flush();
}

void log_init(void) {
    stdio_init_all();
}

void log_info(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_write("info", format, args);
    va_end(args);
}

void log_warn(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_write("warn", format, args);
    va_end(args);
}

void log_error(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_write("error", format, args);
    va_end(args);
}

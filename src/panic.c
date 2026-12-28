#include "grim/panic.h"
#include "grim/log.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

[[noreturn]] void grim_panic_impl(const char *file, int line, const char *fmt, ...) {
    char msg[512] = {};

    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    grim_log_write(GRIM_LOG_FATAL, file, line, "PANIC: %s", msg);

#ifndef NDEBUG
    GRIM_TRAP();
#endif
    abort();
}

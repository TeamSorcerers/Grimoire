#include "grim/log.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
    #include <direct.h>
    #define grim_mkdir(path) _mkdir(path)
#else
    #include <sys/stat.h>
    #define grim_mkdir(path) mkdir((path), 0755)
#endif

constexpr size_t MAX_SINKS = 8;
constexpr size_t LOG_MSG_BUF_SIZE = 1024;
constexpr size_t LOG_PATH_BUF_SIZE = 512;

typedef struct {
    GrimLogSinkFn fn;
    void *user_data;
} LogSinkEntry;

typedef struct {
    GrimLogLevel min_level;
    GrimLogOutput output;
    bool use_colors;
    bool enable_rotation;
    size_t max_file_size;
    uint32_t max_backups;
    size_t current_file_size;
    FILE *file;
    char file_path[LOG_PATH_BUF_SIZE];
    LogSinkEntry sinks[MAX_SINKS];
    size_t sink_count;
} LogState;

static LogState g_log = {
    .min_level = GRIM_LOG_TRACE,
    .output = GRIM_LOG_OUT_CONSOLE,
    .use_colors = true,
};

// -----------------------------------------------------------------------------
// Helpers internos
// -----------------------------------------------------------------------------

static const char *log_level_label(GrimLogLevel level) {
    switch (level) {
        case GRIM_LOG_TRACE: return "TRACE";
        case GRIM_LOG_DEBUG: return "DEBUG";
        case GRIM_LOG_INFO:  return "INFO ";
        case GRIM_LOG_WARN:  return "WARN ";
        case GRIM_LOG_ERROR: return "ERROR";
        case GRIM_LOG_FATAL: return "FATAL";
    }
    return "UNKWN";
}

static const char *log_level_color(GrimLogLevel level) {
    switch (level) {
        case GRIM_LOG_TRACE: return "\x1b[90m";
        case GRIM_LOG_DEBUG: return "\x1b[36m";
        case GRIM_LOG_INFO:  return "\x1b[32m";
        case GRIM_LOG_WARN:  return "\x1b[33m";
        case GRIM_LOG_ERROR: return "\x1b[31m";
        case GRIM_LOG_FATAL: return "\x1b[1;31m";
    }
    return "\x1b[0m";
}

static const char *base_filename(const char *path) {
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    const char *sep = slash;
    if (bslash && (!sep || bslash > sep)) {
        sep = bslash;
    }
    return sep ? (sep + 1) : path;
}

static GrimError ensure_dir_exists(const char *dir) {
    if (!dir || dir[0] == '\0') {
        return GRIM_OK;
    }
    if (grim_mkdir(dir) == 0 || errno == EEXIST) {
        return GRIM_OK;
    }
    return GRIM_ERR_IO_READ;
}

static void rotate_log_files(void) {
    if (!g_log.enable_rotation || g_log.file_path[0] == '\0') {
        return;
    }

    if (g_log.file) {
        fclose(g_log.file);
        g_log.file = nullptr;
    }

    char old_path[LOG_PATH_BUF_SIZE + 16] = {};
    char new_path[LOG_PATH_BUF_SIZE + 16] = {};

    if (g_log.max_backups > 0) {
        snprintf(old_path, sizeof(old_path), "%s.%u", g_log.file_path, g_log.max_backups);
        remove(old_path);

        for (uint32_t i = g_log.max_backups; i > 1; i--) {
            snprintf(old_path, sizeof(old_path), "%s.%u", g_log.file_path, i - 1);
            snprintf(new_path, sizeof(new_path), "%s.%u", g_log.file_path, i);
            rename(old_path, new_path);
        }

        snprintf(new_path, sizeof(new_path), "%s.1", g_log.file_path);
        rename(g_log.file_path, new_path);
    }

    g_log.file = fopen(g_log.file_path, "wb");
    g_log.current_file_size = 0;
}

static void dispatch_log(GrimLogLevel level, const char *file, int line, const char *message) {
    time_t now = time(nullptr);
    struct tm tm_buf = {};
#if defined(_WIN32)
    localtime_s(&tm_buf, &now);
#else
    localtime_r(&now, &tm_buf);
#endif

    char time_str[16] = {};
    strftime(time_str, sizeof(time_str), "%H:%M:%S", &tm_buf);

    const char *short_file = base_filename(file);

    if (g_log.output & GRIM_LOG_OUT_CONSOLE) {
        FILE *stream = (level >= GRIM_LOG_WARN) ? stderr : stdout;
        if (g_log.use_colors) {
            fprintf(stream, "%s[%s] [%s]\x1b[0m %s:%d: %s\n",
                    log_level_color(level), time_str, log_level_label(level),
                    short_file, line, message);
        } else {
            fprintf(stream, "[%s] [%s] %s:%d: %s\n",
                    time_str, log_level_label(level), short_file, line, message);
        }
        fflush(stream);
    }

    if ((g_log.output & GRIM_LOG_OUT_FILE) && g_log.file) {
        int written = fprintf(g_log.file, "[%s] [%s] %s:%d: %s\n",
                              time_str, log_level_label(level), short_file, line, message);
        fflush(g_log.file);
        if (written > 0) {
            g_log.current_file_size += (size_t)written;
            if (g_log.enable_rotation && g_log.max_file_size > 0 &&
                g_log.current_file_size >= g_log.max_file_size) {
                rotate_log_files();
            }
        }
    }

    if (g_log.sink_count > 0) {
        GrimLogEvent event = {
            .level = level,
            .file = short_file,
            .line = line,
            .time_str = time_str,
            .message = message,
        };
        for (size_t i = 0; i < g_log.sink_count; i++) {
            g_log.sinks[i].fn(&event, g_log.sinks[i].user_data);
        }
    }
}

// -----------------------------------------------------------------------------
// Backend de texto para GrimWriter (permite serializar structs direto no log)
// -----------------------------------------------------------------------------

typedef struct {
    char buf[LOG_MSG_BUF_SIZE];
    size_t offset;
    bool first_field;
} TextLogCtx;

static void text_append(TextLogCtx *t, const char *str) {
    if (!str || t->offset >= sizeof(t->buf) - 1) {
        return;
    }
    size_t avail = sizeof(t->buf) - 1 - t->offset;
    size_t len = strlen(str);
    if (len > avail) {
        len = avail;
    }
    memcpy(t->buf + t->offset, str, len);
    t->offset += len;
    t->buf[t->offset] = '\0';
}

static GrimError text_begin_struct(void *ctx, const char *name) {
    TextLogCtx *t = (TextLogCtx *)ctx;
    if (name && name[0] != '\0') {
        text_append(t, name);
        text_append(t, " ");
    }
    text_append(t, "{ ");
    t->first_field = true;
    return GRIM_OK;
}

static GrimError text_write_field_name(void *ctx, const char *name) {
    TextLogCtx *t = (TextLogCtx *)ctx;
    if (!t->first_field) {
        text_append(t, ", ");
    }
    t->first_field = false;
    text_append(t, name);
    text_append(t, " = ");
    return GRIM_OK;
}

static GrimError text_end_struct(void *ctx) {
    TextLogCtx *t = (TextLogCtx *)ctx;
    text_append(t, " }");
    return GRIM_OK;
}

static GrimError text_write_bytes(void *ctx, const void *data, size_t size) {
    TextLogCtx *t = (TextLogCtx *)ctx;
    char tmp[64] = {};

    if (size == 1) {
        snprintf(tmp, sizeof(tmp), "%u", *(const uint8_t *)data);
    } else if (size == 4) {
        snprintf(tmp, sizeof(tmp), "%d", *(const int32_t *)data);
    } else if (size == 8) {
        snprintf(tmp, sizeof(tmp), "%lld", (long long)*(const int64_t *)data);
    } else {
        size_t copy = size < sizeof(tmp) - 1 ? size : sizeof(tmp) - 1;
        memcpy(tmp, data, copy);
        tmp[copy] = '\0';
    }
    text_append(t, tmp);
    return GRIM_OK;
}

static GrimError text_write_bool(void *ctx, bool value) {
    text_append((TextLogCtx *)ctx, value ? "true" : "false");
    return GRIM_OK;
}

static GrimError text_write_f32(void *ctx, float value) {
    char tmp[64] = {};
    snprintf(tmp, sizeof(tmp), "%.2f", (double)value);
    text_append((TextLogCtx *)ctx, tmp);
    return GRIM_OK;
}

static GrimError text_write_f64(void *ctx, double value) {
    char tmp[64] = {};
    snprintf(tmp, sizeof(tmp), "%.4f", value);
    text_append((TextLogCtx *)ctx, tmp);
    return GRIM_OK;
}

static GrimError text_write_str(void *ctx, const char *value) {
    TextLogCtx *t = (TextLogCtx *)ctx;
    text_append(t, "\"");
    text_append(t, value ? value : "");
    text_append(t, "\"");
    return GRIM_OK;
}

// -----------------------------------------------------------------------------
// API Pública
// -----------------------------------------------------------------------------

GrimError grim_log_init(const GrimLogConfig *cfg) {
    if (!cfg) {
        return GRIM_ERR_INVALID_ARG;
    }

    grim_log_shutdown();

    g_log.min_level = cfg->min_level;
    g_log.output = cfg->output;
    g_log.use_colors = cfg->use_colors;
    g_log.enable_rotation = cfg->enable_rotation;
    g_log.max_file_size = cfg->max_file_size;
    g_log.max_backups = cfg->max_backups;

    if (cfg->output & GRIM_LOG_OUT_FILE) {
        const char *dir = (cfg->log_dir && cfg->log_dir[0] != '\0') ? cfg->log_dir : ".";
        const char *name = (cfg->file_name && cfg->file_name[0] != '\0') ? cfg->file_name : "grimoire.log";

        GrimError err = ensure_dir_exists(dir);
        if (err != GRIM_OK) {
            return err;
        }

        int n = snprintf(g_log.file_path, sizeof(g_log.file_path), "%s/%s", dir, name);
        if (n < 0 || (size_t)n >= sizeof(g_log.file_path)) {
            return GRIM_ERR_OUT_OF_MEMORY;
        }

        g_log.file = fopen(g_log.file_path, "ab");
        if (!g_log.file) {
            return GRIM_ERR_IO_READ;
        }

        fseek(g_log.file, 0, SEEK_END);
        long pos = ftell(g_log.file);
        g_log.current_file_size = pos > 0 ? (size_t)pos : 0;
    }

    return GRIM_OK;
}

void grim_log_shutdown(void) {
    if (g_log.file) {
        fclose(g_log.file);
        g_log.file = nullptr;
    }
    g_log.current_file_size = 0;
    g_log.sink_count = 0;
}

void grim_log_set_level(GrimLogLevel level) { g_log.min_level = level; }
void grim_log_set_output(GrimLogOutput output) { g_log.output = output; }
void grim_log_set_colors(bool enabled) { g_log.use_colors = enabled; }

GrimError grim_log_add_sink(GrimLogSinkFn fn, void *user_data) {
    if (!fn) {
        return GRIM_ERR_INVALID_ARG;
    }
    if (g_log.sink_count >= MAX_SINKS) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }
    g_log.sinks[g_log.sink_count++] = (LogSinkEntry){ .fn = fn, .user_data = user_data };
    return GRIM_OK;
}

void grim_log_clear_sinks(void) {
    g_log.sink_count = 0;
}

void grim_log_write(GrimLogLevel level, const char *file, int line, const char *fmt, ...) {
    if (level < g_log.min_level) {
        return;
    }

    char message[LOG_MSG_BUF_SIZE] = {};
    va_list args;
    va_start(args, fmt);
    vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);

    dispatch_log(level, file, line, message);
}

void grim_log_write_struct(
    GrimLogLevel level,
    const char *file,
    int line,
    const char *label,
    const void *data,
    GrimSerializeFn serialize_fn
) {
    if (level < g_log.min_level || !data || !serialize_fn) {
        return;
    }

    TextLogCtx ctx = {};
    if (label && label[0] != '\0') {
        text_append(&ctx, label);
        text_append(&ctx, ": ");
    }

    GrimWriter writer = {
        .ctx = &ctx,
        .write_bytes = text_write_bytes,
        .begin_struct = text_begin_struct,
        .write_field_name = text_write_field_name,
        .end_struct = text_end_struct,
        .write_bool = text_write_bool,
        .write_f32 = text_write_f32,
        .write_f64 = text_write_f64,
        .write_str = text_write_str,
    };

    GrimError err = serialize_fn(data, &writer);
    if (err != GRIM_OK) {
        text_append(&ctx, " [serialization error]");
    }

    dispatch_log(level, file, line, ctx.buf);
}

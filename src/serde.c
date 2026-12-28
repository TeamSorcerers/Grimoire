#include "grim/serde.h"

#include <string.h>

static GrimError write_field_name_if_needed(GrimWriter *w, const char *name) {
    if (name && w->write_field_name) {
        return w->write_field_name(w->ctx, name);
    }
    return GRIM_OK;
}

static GrimError write_field(GrimWriter *w, const char *name, const void *data, size_t size) {
    if (!w || !w->write_bytes) {
        return GRIM_ERR_INVALID_ARG;
    }
    if (name && w->write_field_name) {
        GrimError err = w->write_field_name(w->ctx, name);
        if (err != GRIM_OK) {
            return err;
        }
    }
    return w->write_bytes(w->ctx, data, size);
}

static GrimError read_raw(GrimReader *r, void *out, size_t size) {
    if (!r || !r->read_bytes || !out) {
        return GRIM_ERR_INVALID_ARG;
    }
    return r->read_bytes(r->ctx, out, size);
}

GrimError grim_ser_bool(GrimWriter *w, const char *name, bool value) {
    if (!w) return GRIM_ERR_INVALID_ARG;
    if (w->write_bool) {
        GrimError err = write_field_name_if_needed(w, name);
        if (err != GRIM_OK) return err;
        return w->write_bool(w->ctx, value);
    }
    uint8_t byte = value ? 1 : 0;
    return write_field(w, name, &byte, sizeof(byte));
}

GrimError grim_ser_i32(GrimWriter *w, const char *name, int32_t value) {
    return write_field(w, name, &value, sizeof(value));
}

GrimError grim_ser_u32(GrimWriter *w, const char *name, uint32_t value) {
    return write_field(w, name, &value, sizeof(value));
}

GrimError grim_ser_i64(GrimWriter *w, const char *name, int64_t value) {
    return write_field(w, name, &value, sizeof(value));
}

GrimError grim_ser_u64(GrimWriter *w, const char *name, uint64_t value) {
    return write_field(w, name, &value, sizeof(value));
}

GrimError grim_ser_f32(GrimWriter *w, const char *name, float value) {
    if (!w) return GRIM_ERR_INVALID_ARG;
    if (w->write_f32) {
        GrimError err = write_field_name_if_needed(w, name);
        if (err != GRIM_OK) return err;
        return w->write_f32(w->ctx, value);
    }
    return write_field(w, name, &value, sizeof(value));
}

GrimError grim_ser_f64(GrimWriter *w, const char *name, double value) {
    if (!w) return GRIM_ERR_INVALID_ARG;
    if (w->write_f64) {
        GrimError err = write_field_name_if_needed(w, name);
        if (err != GRIM_OK) return err;
        return w->write_f64(w->ctx, value);
    }
    return write_field(w, name, &value, sizeof(value));
}

GrimError grim_ser_str(GrimWriter *w, const char *name, const char *value) {
    if (!w) return GRIM_ERR_INVALID_ARG;
    const char *s = value ? value : "";
    if (w->write_str) {
        GrimError err = write_field_name_if_needed(w, name);
        if (err != GRIM_OK) return err;
        return w->write_str(w->ctx, s);
    }
    uint32_t len = (uint32_t)strlen(s);
    GrimError err = write_field(w, name, &len, sizeof(len));
    if (err != GRIM_OK) {
        return err;
    }
    return len > 0 ? w->write_bytes(w->ctx, s, len) : GRIM_OK;
}

GrimBoolResult grim_de_bool(GrimReader *r) {
    uint8_t byte = 0;
    GrimError err = read_raw(r, &byte, sizeof(byte));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimBoolResult, err);
    }
    return GRIM_OK_VAL(GrimBoolResult, byte != 0);
}

GrimI32Result grim_de_i32(GrimReader *r) {
    int32_t val = 0;
    GrimError err = read_raw(r, &val, sizeof(val));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimI32Result, err);
    }
    return GRIM_OK_VAL(GrimI32Result, val);
}

GrimU32Result grim_de_u32(GrimReader *r) {
    uint32_t val = 0;
    GrimError err = read_raw(r, &val, sizeof(val));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimU32Result, err);
    }
    return GRIM_OK_VAL(GrimU32Result, val);
}

GrimI64Result grim_de_i64(GrimReader *r) {
    int64_t val = 0;
    GrimError err = read_raw(r, &val, sizeof(val));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimI64Result, err);
    }
    return GRIM_OK_VAL(GrimI64Result, val);
}

GrimU64Result grim_de_u64(GrimReader *r) {
    uint64_t val = 0;
    GrimError err = read_raw(r, &val, sizeof(val));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimU64Result, err);
    }
    return GRIM_OK_VAL(GrimU64Result, val);
}

GrimF32Result grim_de_f32(GrimReader *r) {
    float val = 0.0f;
    GrimError err = read_raw(r, &val, sizeof(val));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimF32Result, err);
    }
    return GRIM_OK_VAL(GrimF32Result, val);
}

GrimF64Result grim_de_f64(GrimReader *r) {
    double val = 0.0;
    GrimError err = read_raw(r, &val, sizeof(val));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimF64Result, err);
    }
    return GRIM_OK_VAL(GrimF64Result, val);
}

GrimSizeResult grim_de_str(GrimReader *r, char *out_buf, size_t max_len) {
    if (!out_buf || max_len == 0) {
        return GRIM_ERR_VAL(GrimSizeResult, GRIM_ERR_INVALID_ARG);
    }
    uint32_t len = 0;
    GrimError err = read_raw(r, &len, sizeof(len));
    if (err != GRIM_OK) {
        return GRIM_ERR_VAL(GrimSizeResult, err);
    }
    if ((size_t)len >= max_len) {
        return GRIM_ERR_VAL(GrimSizeResult, GRIM_ERR_OUT_OF_MEMORY);
    }
    if (len > 0) {
        err = read_raw(r, out_buf, len);
        if (err != GRIM_OK) {
            return GRIM_ERR_VAL(GrimSizeResult, err);
        }
    }
    out_buf[len] = '\0';
    return GRIM_OK_VAL(GrimSizeResult, (size_t)len);
}

static GrimError buf_write_bytes(void *ctx, const void *data, size_t size) {
    GrimBufStream *s = (GrimBufStream *)ctx;
    if (s->offset + size > s->capacity) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }
    memcpy(s->data + s->offset, data, size);
    s->offset += size;
    return GRIM_OK;
}

static GrimError buf_read_bytes(void *ctx, void *out_data, size_t size) {
    GrimBufStream *s = (GrimBufStream *)ctx;
    if (s->offset + size > s->capacity) {
        return GRIM_ERR_IO_READ;
    }
    memcpy(out_data, s->data + s->offset, size);
    s->offset += size;
    return GRIM_OK;
}

GrimWriter grim_buf_writer(GrimBufStream *stream) {
    return (GrimWriter){ .ctx = stream, .write_bytes = buf_write_bytes };
}

GrimReader grim_buf_reader(GrimBufStream *stream) {
    return (GrimReader){ .ctx = stream, .read_bytes = buf_read_bytes };
}

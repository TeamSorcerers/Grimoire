#include <string.h>

#include "grim/log.h"
#include "grim/panic.h"
#include "grim/serde.h"

typedef struct {
    int32_t hp;
    float x;
    bool alive;
    const char *name;
} SampleEntity;

static GrimError sample_serialize(const void *data, GrimWriter *w) {
    const SampleEntity *self = (const SampleEntity *)data;
    GrimError err = w->begin_struct ? w->begin_struct(w->ctx, "SampleEntity") : GRIM_OK;
    if (err != GRIM_OK) return err;
    if ((err = grim_ser_i32(w, "hp", self->hp)) != GRIM_OK) return err;
    if ((err = grim_ser_f32(w, "x", self->x)) != GRIM_OK) return err;
    if ((err = grim_ser_bool(w, "alive", self->alive)) != GRIM_OK) return err;
    if ((err = grim_ser_str(w, "name", self->name)) != GRIM_OK) return err;
    return w->end_struct ? w->end_struct(w->ctx) : GRIM_OK;
}

typedef struct {
    int32_t calls;
    char last_msg[256];
} SinkCapture;

static void capture_sink(const GrimLogEvent *event, void *user_data) {
    SinkCapture *cap = (SinkCapture *)user_data;
    cap->calls++;
    strncpy(cap->last_msg, event->message, sizeof(cap->last_msg) - 1);
    cap->last_msg[sizeof(cap->last_msg) - 1] = '\0';
}

int main(void) {
    GrimError err = grim_log_init(&(GrimLogConfig){
        .min_level       = GRIM_LOG_INFO,
        .output          = GRIM_LOG_OUT_FILE,
        .use_colors      = false,
        .log_dir         = "logs",
        .file_name       = "test_log.log",
        .enable_rotation = true,
        .max_file_size   = 256,
        .max_backups     = 2,
    });
    GRIM_ASSERT(err == GRIM_OK, "Falha ao iniciar logger: %s", grim_error_str(err));

    SinkCapture cap = {};
    GRIM_ASSERT(grim_log_add_sink(capture_sink, &cap) == GRIM_OK, "Falha ao adicionar sink");

    grim_log(GRIM_LOG_DEBUG, "Ignorado abaixo de INFO");
    GRIM_ASSERT(cap.calls == 0, "DEBUG nao deveria ser emitido");

    grim_log(GRIM_LOG_INFO, "Mensagem %d", 1);
    GRIM_ASSERT(cap.calls == 1, "INFO deveria ser emitido");

    SampleEntity ent = { .hp = 100, .x = 12.5f, .alive = true, .name = "Gamedroit" };
    grim_log_struct(GRIM_LOG_INFO, "Entidade", &ent, sample_serialize);
    GRIM_ASSERT(cap.calls == 2, "Log de struct deveria chamar sink");
    GRIM_ASSERT(
        strcmp(cap.last_msg, "Entidade: SampleEntity { hp = 100, x = 12.50, alive = true, name = \"Gamedroit\" }") == 0,
        "Formatacao de struct inesperada: %s",
        cap.last_msg
    );

    grim_log_clear_sinks();
    grim_log(GRIM_LOG_WARN, "Apos limpar sinks");
    GRIM_ASSERT(cap.calls == 2, "Sink nao deveria ser chamado apos clear");

    grim_log_shutdown();
    return 0;
}

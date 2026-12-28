#include <string.h>

#include "grim/panic.h"
#include "grim/serde.h"

typedef struct {
    int32_t hp;
    float x;
    float y;
    bool alive;
    char name[32];
} Player;

GRIM_DECL_SERDE(Player);

GrimError Player_serialize(const Player *self, GrimWriter *w) {
    if (w->begin_struct) {
        GrimError err = w->begin_struct(w->ctx, "Player");
        if (err != GRIM_OK) return err;
    }

    GrimError err = GRIM_OK;
    if ((err = grim_ser_i32(w, "hp", self->hp)) != GRIM_OK) return err;
    if ((err = grim_ser_f32(w, "x", self->x)) != GRIM_OK) return err;
    if ((err = grim_ser_f32(w, "y", self->y)) != GRIM_OK) return err;
    if ((err = grim_ser_bool(w, "alive", self->alive)) != GRIM_OK) return err;
    if ((err = grim_ser_str(w, "name", self->name)) != GRIM_OK) return err;

    return w->end_struct ? w->end_struct(w->ctx) : GRIM_OK;
}

GrimError Player_deserialize(Player *self, GrimReader *r) {
    GRIM_TRY(grim_de_i32(r), self->hp);
    GRIM_TRY(grim_de_f32(r), self->x);
    GRIM_TRY(grim_de_f32(r), self->y);
    GRIM_TRY(grim_de_bool(r), self->alive);

    size_t len = 0;
    GRIM_TRY(grim_de_str(r, self->name, sizeof(self->name)), len);
    (void)len;
    return GRIM_OK;
}

int main(void) {
    Player original = { .hp = 100, .x = 12.5f, .y = 30.0f, .alive = true, .name = "Gamedroit" };
    uint8_t raw[128] = {};

    GrimBufStream write_stream = { .data = raw, .capacity = sizeof(raw), .offset = 0 };
    GrimWriter writer = grim_buf_writer(&write_stream);
    GRIM_ASSERT(Player_serialize(&original, &writer) == GRIM_OK, "Falha ao serializar");

    Player loaded = {};
    GrimBufStream read_stream = { .data = raw, .capacity = write_stream.offset, .offset = 0 };
    GrimReader reader = grim_buf_reader(&read_stream);
    GRIM_ASSERT(Player_deserialize(&loaded, &reader) == GRIM_OK, "Falha ao desserializar");

    GRIM_ASSERT(loaded.hp == original.hp, "hp divergente");
    GRIM_ASSERT(loaded.x == original.x && loaded.y == original.y, "posicao divergente");
    GRIM_ASSERT(loaded.alive == original.alive, "alive divergente");
    GRIM_ASSERT(strcmp(loaded.name, original.name) == 0, "name divergente");

    return 0;
}

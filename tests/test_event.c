#include "grim/arena.h"
#include "grim/event.h"
#include "grim/panic.h"

typedef struct {
    int32_t calls;
    int32_t last_width;
    bool consume;
} ResizeSpy;

static bool on_resize(const GrimEvent *event, void *user_data) {
    ResizeSpy *spy = (ResizeSpy *)user_data;
    spy->calls++;
    spy->last_width = event->as.window.width;
    return spy->consume;
}

int main(void) {
    GrimArena arena = {};
    GRIM_ASSERT(grim_arena_init(&arena, 16 * 1024) == GRIM_OK, "Falha ao criar arena");

    GrimEventBus *bus = nullptr;
    GRIM_ASSERT(grim_event_bus_init(&bus, &arena) == GRIM_OK, "Falha ao criar event bus");

    ResizeSpy first = { .consume = false };
    ResizeSpy second = { .consume = false };
    GrimEventHandle h1 = {};
    GrimEventHandle h2 = {};

    GRIM_ASSERT(grim_event_subscribe(bus, GRIM_EVENT_WINDOW_RESIZED, on_resize, &first, &h1) == GRIM_OK, "Falha ao inscrever first");
    GRIM_ASSERT(grim_event_subscribe(bus, GRIM_EVENT_WINDOW_RESIZED, on_resize, &second, &h2) == GRIM_OK, "Falha ao inscrever second");

    GrimEvent ev = {
        .type = GRIM_EVENT_WINDOW_RESIZED,
        .as.window = { .width = 1920, .height = 1080 },
    };

    /* Ambos devem receber quando ninguém consome */
    GRIM_ASSERT(!grim_event_emit(bus, &ev), "Evento nao deveria ser consumido");
    GRIM_ASSERT(first.calls == 1 && second.calls == 1, "Ambos listeners deveriam ser chamados");
    GRIM_ASSERT(first.last_width == 1920, "Payload incorreto");

    /* Consumo interrompe a propagação */
    first.consume = true;
    GRIM_ASSERT(grim_event_emit(bus, &ev), "Evento deveria ser consumido");
    GRIM_ASSERT(first.calls == 2 && second.calls == 1, "Second nao deveria ser chamado apos consume");

    /* Unsubscribe remove o listener e rejeita remoção duplicada */
    GRIM_ASSERT(grim_event_unsubscribe(bus, h1), "Falha ao remover h1");
    GRIM_ASSERT(!grim_event_unsubscribe(bus, h1), "Remocao duplicada deveria retornar false");

    GRIM_ASSERT(!grim_event_emit(bus, &ev), "Evento nao deveria ser consumido apos remover h1");
    GRIM_ASSERT(second.calls == 2, "Second deveria voltar a receber o evento");

    grim_event_bus_clear(bus);
    GRIM_ASSERT(!grim_event_emit(bus, &ev), "Clear deveria remover todos os listeners");
    GRIM_ASSERT(second.calls == 2, "Nenhum listener deveria ser chamado apos clear");

    grim_arena_destroy(&arena);
    return 0;
}

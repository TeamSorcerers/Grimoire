#include "grim/event.h"

typedef struct {
    GrimEventFn fn;
    void *user_data;
    uint32_t generation;
    bool active;
} EventListenerSlot;

typedef struct {
    EventListenerSlot slots[GRIM_EVENT_MAX_LISTENERS];
} EventListenerList;

struct GrimEventBus {
    EventListenerList lists[GRIM_EVENT_TYPE_COUNT];
};

static bool is_valid_type(GrimEventType type) {
    return type > GRIM_EVENT_NONE && type < GRIM_EVENT_TYPE_COUNT;
}

GrimError grim_event_bus_init(GrimEventBus **out_bus, GrimArena *arena) {
    if (!out_bus || !arena) {
        return GRIM_ERR_INVALID_ARG;
    }

    void *raw = nullptr;
    GRIM_TRY(grim_arena_alloc_zero(arena, sizeof(GrimEventBus), alignof(GrimEventBus)), raw);

    *out_bus = (GrimEventBus *)raw;
    return GRIM_OK;
}

void grim_event_bus_clear(GrimEventBus *bus) {
    if (!bus) {
        return;
    }

    for (size_t t = 0; t < GRIM_EVENT_TYPE_COUNT; t++) {
        for (size_t i = 0; i < GRIM_EVENT_MAX_LISTENERS; i++) {
            EventListenerSlot *slot = &bus->lists[t].slots[i];
            slot->fn = nullptr;
            slot->user_data = nullptr;
            slot->active = false;
            slot->generation++;
        }
    }
}

GrimError grim_event_subscribe(
    GrimEventBus *bus,
    GrimEventType type,
    GrimEventFn fn,
    void *user_data,
    GrimEventHandle *out_handle
) {
    if (!bus || !is_valid_type(type) || !fn) {
        return GRIM_ERR_INVALID_ARG;
    }

    EventListenerList *list = &bus->lists[type];
    for (uint32_t i = 0; i < GRIM_EVENT_MAX_LISTENERS; i++) {
        EventListenerSlot *slot = &list->slots[i];
        if (!slot->active) {
            slot->fn = fn;
            slot->user_data = user_data;
            slot->active = true;
            slot->generation++;

            if (out_handle) {
                *out_handle = (GrimEventHandle){
                    .type = type,
                    .slot = i,
                    .generation = slot->generation,
                };
            }
            return GRIM_OK;
        }
    }

    return GRIM_ERR_OUT_OF_MEMORY;
}

bool grim_event_unsubscribe(GrimEventBus *bus, GrimEventHandle handle) {
    if (!bus || !is_valid_type(handle.type) || handle.slot >= GRIM_EVENT_MAX_LISTENERS) {
        return false;
    }

    EventListenerSlot *slot = &bus->lists[handle.type].slots[handle.slot];
    if (!slot->active || slot->generation != handle.generation) {
        return false;
    }

    slot->fn = nullptr;
    slot->user_data = nullptr;
    slot->active = false;
    slot->generation++;
    return true;
}

bool grim_event_emit(GrimEventBus *bus, const GrimEvent *event) {
    if (!bus || !event || !is_valid_type(event->type)) {
        return false;
    }

    EventListenerList *list = &bus->lists[event->type];
    for (size_t i = 0; i < GRIM_EVENT_MAX_LISTENERS; i++) {
        EventListenerSlot *slot = &list->slots[i];
        if (slot->active && slot->fn) {
            if (slot->fn(event, slot->user_data)) {
                return true;
            }
        }
    }

    return false;
}

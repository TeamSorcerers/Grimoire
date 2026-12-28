#include "grim/arena.h"

#include <stdlib.h>
#include <string.h>

static size_t align_forward(size_t offset, size_t align) {
    size_t a = (align > 0) ? align : GRIM_DEFAULT_ALIGN;
    size_t mask = a - 1;
    return (offset + mask) & ~mask;
}

GrimError grim_arena_init(GrimArena *arena, size_t capacity) {
    if (!arena || capacity == 0) {
        return GRIM_ERR_INVALID_ARG;
    }

    uint8_t *buf = (uint8_t *)malloc(capacity);
    if (!buf) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }

    *arena = (GrimArena){
        .base = buf,
        .capacity = capacity,
        .offset = 0,
        .peak_offset = 0,
    };
    return GRIM_OK;
}

void grim_arena_destroy(GrimArena *arena) {
    if (!arena) {
        return;
    }
    free(arena->base);
    *arena = (GrimArena){};
}

GrimPtrResult grim_arena_alloc(GrimArena *arena, size_t size, size_t align) {
    if (!arena || !arena->base || size == 0) {
        return GRIM_ERR_VAL(GrimPtrResult, GRIM_ERR_INVALID_ARG);
    }

    size_t aligned_offset = align_forward(arena->offset, align);
    if (aligned_offset > arena->capacity || size > arena->capacity - aligned_offset) {
        return GRIM_ERR_VAL(GrimPtrResult, GRIM_ERR_OUT_OF_MEMORY);
    }

    void *ptr = arena->base + aligned_offset;
    arena->offset = aligned_offset + size;
    if (arena->offset > arena->peak_offset) {
        arena->peak_offset = arena->offset;
    }

    return GRIM_OK_VAL(GrimPtrResult, ptr);
}

GrimPtrResult grim_arena_alloc_zero(GrimArena *arena, size_t size, size_t align) {
    GrimPtrResult res = grim_arena_alloc(arena, size, align);
    if (res.ok) {
        memset(res.value, 0, size);
    }
    return res;
}

void grim_arena_reset(GrimArena *arena) {
    if (!arena) {
        return;
    }
    arena->offset = 0;
}

GrimArenaMark grim_arena_mark(GrimArena *arena) {
    return (GrimArenaMark){
        .arena = arena,
        .saved_offset = arena ? arena->offset : 0,
    };
}

void grim_arena_rewind(GrimArenaMark mark) {
    if (mark.arena && mark.saved_offset <= mark.arena->capacity) {
        mark.arena->offset = mark.saved_offset;
    }
}

GrimError grim_memory_init(
    GrimMemory *mem,
    size_t persistent_size,
    size_t scene_size,
    size_t scratch_size
) {
    if (!mem) {
        return GRIM_ERR_INVALID_ARG;
    }

    *mem = (GrimMemory){};

    GrimError err = grim_arena_init(&mem->persistent, persistent_size);
    if (err != GRIM_OK) {
        return err;
    }

    err = grim_arena_init(&mem->scene, scene_size);
    if (err != GRIM_OK) {
        grim_memory_destroy(mem);
        return err;
    }

    err = grim_arena_init(&mem->scratch, scratch_size);
    if (err != GRIM_OK) {
        grim_memory_destroy(mem);
        return err;
    }

    return GRIM_OK;
}

void grim_memory_destroy(GrimMemory *mem) {
    if (!mem) {
        return;
    }
    grim_arena_destroy(&mem->scratch);
    grim_arena_destroy(&mem->scene);
    grim_arena_destroy(&mem->persistent);
}

#include "grim/pool.h"

#include <string.h>

static size_t align_up(size_t value, size_t align) {
    size_t mask = align - 1;
    return (value + mask) & ~mask;
}

static void rebuild_free_list(GrimPool *pool) {
    pool->free_list = nullptr;
    pool->used_count = 0;

    /* Encadeia de trás para frente para que o primeiro alloc saia em base + 0. */
    for (size_t i = pool->capacity; i > 0; i--) {
        GrimPoolNode *node = (GrimPoolNode *)(pool->base + (i - 1) * pool->slot_size);
        node->next = pool->free_list;
        pool->free_list = node;
    }
}

GrimError grim_pool_init(
    GrimPool *pool,
    GrimArena *arena,
    size_t slot_size,
    size_t slot_align,
    size_t capacity
) {
    if (!pool || !arena || slot_size == 0 || capacity == 0) {
        return GRIM_ERR_INVALID_ARG;
    }

    size_t align = (slot_align > 0) ? slot_align : GRIM_DEFAULT_ALIGN;
    if (align < alignof(GrimPoolNode)) {
        align = alignof(GrimPoolNode);
    }

    size_t min_size = (slot_size < sizeof(GrimPoolNode)) ? sizeof(GrimPoolNode) : slot_size;
    size_t aligned_slot_size = align_up(min_size, align);

    if (capacity > SIZE_MAX / aligned_slot_size) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }

    size_t total_size = aligned_slot_size * capacity;
    void *raw = nullptr;
    GRIM_TRY(grim_arena_alloc(arena, total_size, align), raw);

    *pool = (GrimPool){
        .base = (uint8_t *)raw,
        .slot_size = aligned_slot_size,
        .slot_align = align,
        .capacity = capacity,
        .used_count = 0,
        .peak_count = 0,
        .free_list = nullptr,
    };

    rebuild_free_list(pool);
    return GRIM_OK;
}

GrimPtrResult grim_pool_alloc(GrimPool *pool) {
    if (!pool || !pool->base) {
        return GRIM_ERR_VAL(GrimPtrResult, GRIM_ERR_INVALID_ARG);
    }
    if (!pool->free_list) {
        return GRIM_ERR_VAL(GrimPtrResult, GRIM_ERR_OUT_OF_MEMORY);
    }

    GrimPoolNode *node = pool->free_list;
    pool->free_list = node->next;
    pool->used_count++;
    if (pool->used_count > pool->peak_count) {
        pool->peak_count = pool->used_count;
    }

    return GRIM_OK_VAL(GrimPtrResult, (void *)node);
}

GrimPtrResult grim_pool_alloc_zero(GrimPool *pool) {
    GrimPtrResult res = grim_pool_alloc(pool);
    if (res.ok) {
        memset(res.value, 0, pool->slot_size);
    }
    return res;
}

GrimError grim_pool_free(GrimPool *pool, void *ptr) {
    if (!pool || !pool->base || !ptr) {
        return GRIM_ERR_INVALID_ARG;
    }

    uint8_t *byte_ptr = (uint8_t *)ptr;
    size_t total_bytes = pool->slot_size * pool->capacity;
    if (byte_ptr < pool->base || byte_ptr >= pool->base + total_bytes) {
        return GRIM_ERR_INVALID_ARG;
    }

    size_t offset = (size_t)(byte_ptr - pool->base);
    if ((offset % pool->slot_size) != 0) {
        return GRIM_ERR_INVALID_ARG;
    }

    GrimPoolNode *node = (GrimPoolNode *)ptr;
    node->next = pool->free_list;
    pool->free_list = node;
    if (pool->used_count > 0) {
        pool->used_count--;
    }

    return GRIM_OK;
}

void grim_pool_reset(GrimPool *pool) {
    if (!pool || !pool->base) {
        return;
    }
    rebuild_free_list(pool);
}

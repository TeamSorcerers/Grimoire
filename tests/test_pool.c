#include <stdint.h>

#include "grim/arena.h"
#include "grim/panic.h"
#include "grim/pool.h"

typedef struct {
    int32_t id;
    float x;
    float y;
} Bullet;

int main(void) {
    GrimArena arena = {};
    GRIM_ASSERT(grim_arena_init(&arena, 4096) == GRIM_OK, "Falha ao inicializar arena");

    GrimPool pool = {};
    GRIM_ASSERT(GRIM_POOL_INIT(&pool, &arena, Bullet, 3) == GRIM_OK, "Falha ao inicializar pool");

    void *p1 = nullptr;
    void *p2 = nullptr;
    void *p3 = nullptr;
    GRIM_UNWRAP_INTO(grim_pool_alloc_zero(&pool), p1);
    GRIM_UNWRAP_INTO(grim_pool_alloc_zero(&pool), p2);
    GRIM_UNWRAP_INTO(grim_pool_alloc_zero(&pool), p3);

    GRIM_ASSERT(((uintptr_t)p1 % alignof(Bullet)) == 0, "p1 desalinhado");
    GRIM_ASSERT(pool.used_count == 3 && pool.peak_count == 3, "Contadores incorretos");

    /* Pool cheio deve retornar OOM */
    GrimPtrResult full = grim_pool_alloc(&pool);
    GRIM_ASSERT(GRIM_IS_ERR(full) && full.err == GRIM_ERR_OUT_OF_MEMORY, "Esperado OOM no pool cheio");

    /* Libera p2 e reutiliza o mesmo slot */
    GRIM_ASSERT(grim_pool_free(&pool, p2) == GRIM_OK, "Falha ao liberar p2");
    GRIM_ASSERT(pool.used_count == 2, "used_count deveria ser 2");

    void *p4 = nullptr;
    GRIM_UNWRAP_INTO(grim_pool_alloc(&pool), p4);
    GRIM_ASSERT(p4 == p2, "Pool deveria reutilizar slot liberado");

    /* Ponteiro inválido deve falhar */
    int32_t stack_var = 0;
    GRIM_ASSERT(grim_pool_free(&pool, &stack_var) == GRIM_ERR_INVALID_ARG, "Deveria rejeitar ponteiro externo");

    /* Reset preserva peak_count */
    grim_pool_reset(&pool);
    GRIM_ASSERT(pool.used_count == 0 && pool.peak_count == 3, "Reset deve preservar peak_count");

    grim_arena_destroy(&arena);
    return 0;
}

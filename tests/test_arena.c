#include <stdint.h>

#include "grim/arena.h"
#include "grim/panic.h"

typedef struct {
    int32_t a;
    double b;
} AlignedSample;

int main(void) {
    GrimMemory mem = {};
    GrimError err = grim_memory_init(&mem, 1024, 2048, 512);
    GRIM_ASSERT(err == GRIM_OK, "Falha ao inicializar GrimMemory: %s", grim_error_str(err));

    void *raw = nullptr;
    GRIM_UNWRAP_INTO(GRIM_ARENA_PUSH_ZERO(&mem.scene, AlignedSample), raw);
    AlignedSample *s = (AlignedSample *)raw;
    GRIM_ASSERT(((uintptr_t)s % alignof(AlignedSample)) == 0, "Ponteiro desalinhado");
    GRIM_ASSERT(s->a == 0 && s->b == 0.0, "Memoria deveria estar zerada");

    GrimArenaMark mark = grim_arena_mark(&mem.scratch);
    void *temp = nullptr;
    GRIM_UNWRAP_INTO(GRIM_ARENA_PUSH_ARRAY(&mem.scratch, uint32_t, 16), temp);
    (void)temp;
    GRIM_ASSERT(mem.scratch.offset > 0, "Offset da scratch deveria ter avancado");

    grim_arena_rewind(mark);
    GRIM_ASSERT(mem.scratch.offset == 0, "Rewind deveria restaurar o offset");

    GrimPtrResult overflow = grim_arena_alloc(&mem.scratch, 1024, GRIM_DEFAULT_ALIGN);
    GRIM_ASSERT(GRIM_IS_ERR(overflow) && overflow.err == GRIM_ERR_OUT_OF_MEMORY, "Overflow deveria retornar OOM");

    grim_arena_reset(&mem.scene);
    GRIM_ASSERT(mem.scene.offset == 0 && mem.scene.peak_offset > 0, "Reset deve preservar peak_offset");

    grim_memory_destroy(&mem);
    return 0;
}

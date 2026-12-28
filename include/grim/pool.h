#pragma once

#include <stddef.h>
#include <stdint.h>

#include "grim/api.h"
#include "grim/arena.h"
#include "grim/error.h"
#include "grim/result.h"

/* Nó intrusivo armazenado dentro de cada slot livre do pool. */
typedef struct GrimPoolNode GrimPoolNode;
struct GrimPoolNode {
    GrimPoolNode *next;
};

/*
 * Alocador de blocos de tamanho fixo com alocação e liberação em tempo O(1).
 * A memória base é alocada a partir de uma GrimArena; o pool não faz malloc
 * nem free próprios.
 */
typedef struct {
    uint8_t *base;          /* Início do buffer de slots dentro da arena. */
    size_t slot_size;       /* Tamanho efetivo de cada slot (já alinhado). */
    size_t slot_align;      /* Alinhamento dos slots em bytes. */
    size_t capacity;        /* Quantidade máxima de slots no pool. */
    size_t used_count;      /* Quantidade atual de slots em uso. */
    size_t peak_count;      /* Maior número simultâneo de slots utilizados. */
    GrimPoolNode *free_list;/* Cabeça da lista encadeada de slots livres. */
} GrimPool;

/*
 * Inicializa um pool alocando seu buffer contíguo a partir de uma GrimArena.
 * Cada slot terá tamanho ajustado para no mínimo sizeof(GrimPoolNode) e
 * arredondado para múltiplo de slot_align.
 *
 * pool:       ponteiro para a struct GrimPool a ser inicializada.
 * arena:      arena de origem onde o buffer será reservado.
 * slot_size:  tamanho desejado de cada elemento em bytes (deve ser > 0).
 * slot_align: alinhamento em potência de 2; se for 0, usa GRIM_DEFAULT_ALIGN.
 * capacity:   quantidade máxima de slots (deve ser > 0).
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG para argumentos inválidos ou
 * GRIM_ERR_OUT_OF_MEMORY se a arena não tiver espaço suficiente.
 */
[[nodiscard]] GRIM_API GrimError grim_pool_init(
    GrimPool *pool,
    GrimArena *arena,
    size_t slot_size,
    size_t slot_align,
    size_t capacity
);

/*
 * Retira um slot livre do pool em tempo O(1). O conteúdo não é inicializado.
 *
 * pool: pool de origem.
 *
 * Retorna GrimPtrResult com o ponteiro para o slot, GRIM_ERR_INVALID_ARG se
 * pool for nulo ou não inicializado, ou GRIM_ERR_OUT_OF_MEMORY se estiver cheio.
 */
[[nodiscard]] GRIM_API GrimPtrResult grim_pool_alloc(GrimPool *pool);

/*
 * Mesmo comportamento de grim_pool_alloc, mas zera os slot_size bytes do slot
 * antes de retornar.
 *
 * pool: pool de origem.
 *
 * Retorna GrimPtrResult com o ponteiro zerado ou o erro correspondente.
 */
[[nodiscard]] GRIM_API GrimPtrResult grim_pool_alloc_zero(GrimPool *pool);

/*
 * Devolve um slot previamente alocado para a free list em tempo O(1).
 *
 * pool: pool proprietário do slot.
 * ptr:  ponteiro retornado anteriormente por grim_pool_alloc(_zero).
 *
 * Retorna GRIM_OK em sucesso ou GRIM_ERR_INVALID_ARG se ptr não pertencer ao
 * intervalo válido do pool ou estiver desalinhado em relação a slot_size.
 */
[[nodiscard]] GRIM_API GrimError grim_pool_free(GrimPool *pool, void *ptr);

/*
 * Reconstrói a free list devolvendo todos os slots ao estado livre em tempo
 * O(capacity), preservando peak_count e o buffer na arena.
 *
 * pool: pool a ser reiniciado.
 */
GRIM_API void grim_pool_reset(GrimPool *pool);

/* Helper tipado para inicializar um pool para um tipo C específico. */
#define GRIM_POOL_INIT(pool_ptr, arena_ptr, Type, capacity) \
    grim_pool_init((pool_ptr), (arena_ptr), sizeof(Type), alignof(Type), (capacity))

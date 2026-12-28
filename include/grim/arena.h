#pragma once

#include <stddef.h>
#include <stdint.h>

#include "grim/api.h"
#include "grim/error.h"
#include "grim/result.h"

/* Alinhamento padrão usado quando nenhum valor explícito é informado. */
constexpr size_t GRIM_DEFAULT_ALIGN = alignof(max_align_t);

/* Alocador linear (bump allocator) sobre um bloco único de memória. */
typedef struct {
    uint8_t *base;      /* Início do buffer alocado com malloc. */
    size_t capacity;    /* Tamanho total do buffer em bytes. */
    size_t offset;      /* Deslocamento atual para a próxima alocação. */
    size_t peak_offset; /* Maior uso simultâneo registrado na vida da arena. */
} GrimArena;

/* Marcação de um estado anterior da arena para rollback temporário. */
typedef struct {
    GrimArena *arena;
    size_t saved_offset;
} GrimArenaMark;

/* Conjuntos de arenas separados por tempo de vida dentro da engine. */
typedef struct {
    GrimArena persistent; /* Dados que vivem durante toda a execução. */
    GrimArena scene;      /* Dados da cena ou fase atual. */
    GrimArena scratch;    /* Memória temporária descartada ao fim do frame. */
} GrimMemory;

/*
 * Inicializa uma arena alocando um único bloco contíguo com capacity bytes.
 *
 * arena:    ponteiro para a struct GrimArena a ser inicializada.
 * capacity: tamanho total do buffer em bytes (deve ser maior que 0).
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG se arena for nula ou
 * capacity for 0, ou GRIM_ERR_OUT_OF_MEMORY se malloc falhar.
 */
[[nodiscard]] GRIM_API GrimError grim_arena_init(GrimArena *arena, size_t capacity);

/*
 * Libera o bloco de memória associado à arena e zera seus campos.
 * É seguro chamar com ponteiro nulo ou com uma arena já destruída.
 *
 * arena: ponteiro para a arena a ser destruída.
 */
GRIM_API void grim_arena_destroy(GrimArena *arena);

/*
 * Aloca size bytes na arena respeitando o alinhamento align em tempo O(1).
 * O conteúdo da memória retornada não é inicializado.
 *
 * arena: arena de destino (precisa estar inicializada).
 * size:  quantidade de bytes a alocar (deve ser maior que 0).
 * align: alinhamento desejado em potência de 2; se for 0, usa GRIM_DEFAULT_ALIGN.
 *
 * Retorna GrimPtrResult com o ponteiro alocado, GRIM_ERR_INVALID_ARG para
 * argumentos inválidos ou GRIM_ERR_OUT_OF_MEMORY se não houver espaço suficiente.
 */
[[nodiscard]] GRIM_API GrimPtrResult grim_arena_alloc(GrimArena *arena, size_t size, size_t align);

/*
 * Mesmo comportamento de grim_arena_alloc, porém zera os bytes alocados antes
 * de retornar o ponteiro.
 *
 * arena: arena de destino.
 * size:  quantidade de bytes a alocar.
 * align: alinhamento desejado em potência de 2; se for 0, usa GRIM_DEFAULT_ALIGN.
 *
 * Retorna GrimPtrResult com o ponteiro zerado ou o erro correspondente.
 */
[[nodiscard]] GRIM_API GrimPtrResult grim_arena_alloc_zero(GrimArena *arena, size_t size, size_t align);

/*
 * Reposiciona o offset da arena para 0 em tempo O(1), invalidando todas as
 * alocações anteriores sem liberar o buffer nem alterar peak_offset.
 *
 * arena: arena a ser reiniciada.
 */
GRIM_API void grim_arena_reset(GrimArena *arena);

/*
 * Salva o offset atual da arena para permitir descarte parcial de alocações
 * temporárias via grim_arena_rewind.
 *
 * arena: arena cujo estado será salvo.
 *
 * Retorna um GrimArenaMark contendo a arena e o offset atual.
 */
GRIM_API GrimArenaMark grim_arena_mark(GrimArena *arena);

/*
 * Restaura o offset da arena para a posição salva em mark, descartando tudo o
 * que foi alocado após a criação da marcação.
 *
 * mark: marcação previamente obtida com grim_arena_mark.
 */
GRIM_API void grim_arena_rewind(GrimArenaMark mark);

/*
 * Inicializa as três arenas padrão de GrimMemory de uma só vez. Em caso de
 * falha parcial, destrói automaticamente as arenas já inicializadas.
 *
 * mem:             estrutura GrimMemory a ser preenchida.
 * persistent_size: capacidade em bytes da arena persistent.
 * scene_size:      capacidade em bytes da arena scene.
 * scratch_size:    capacidade em bytes da arena scratch.
 *
 * Retorna GRIM_OK em sucesso ou o erro da primeira inicialização que falhar.
 */
[[nodiscard]] GRIM_API GrimError grim_memory_init(
    GrimMemory *mem,
    size_t persistent_size,
    size_t scene_size,
    size_t scratch_size
);

/*
 * Destrói as três arenas de GrimMemory na ordem inversa de inicialização.
 *
 * mem: estrutura GrimMemory a ser liberada.
 */
GRIM_API void grim_memory_destroy(GrimMemory *mem);

/* Helpers tipados para alocar structs e arrays respeitando sizeof e alignof. */
#define GRIM_ARENA_PUSH(arena_ptr, Type)     grim_arena_alloc((arena_ptr), sizeof(Type), alignof(Type))

#define GRIM_ARENA_PUSH_ZERO(arena_ptr, Type)     grim_arena_alloc_zero((arena_ptr), sizeof(Type), alignof(Type))

#define GRIM_ARENA_PUSH_ARRAY(arena_ptr, Type, count)     grim_arena_alloc_zero((arena_ptr), sizeof(Type) * (size_t)(count), alignof(Type))

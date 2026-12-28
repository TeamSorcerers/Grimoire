#pragma once

#include <stddef.h>
#include <stdint.h>

#include "grim/api.h"
#include "grim/arena.h"
#include "grim/error.h"
#include "grim/result.h"

/* Magic bytes do formato binário .pak da Grimoire ("GPAK"). */
#define GRIM_PAK_MAGIC 0x4B415047u
#define GRIM_PAK_VERSION 1u

/* Máximo de camadas simultâneas montadas no VFS. */
constexpr size_t GRIM_VFS_MAX_MOUNTS = 16;

/*
 * Representa um arquivo carregado na memória (geralmente em uma GrimArena).
 */
typedef struct {
    uint8_t *data;
    size_t size;
} GrimFileData;

/*
 * Resultado tipado para leitura de arquivos via VFS.
 */
GRIM_DEFINE_RESULT(GrimFileResult, GrimFileData);

/*
 * Entrada de um arquivo em memória (usado para assets embutidos via #embed).
 */
typedef struct {
    const char *path;
    const uint8_t *data;
    size_t size;
} GrimEmbedEntry;

/*
 * Estado do sistema de arquivos virtual em camadas.
 * Camadas montadas por último têm maior prioridade na resolução de caminhos.
 */
typedef struct GrimVfs GrimVfs;

/*
 * Cria e inicializa uma instância do VFS alocada dentro da arena fornecida.
 *
 * out_vfs: ponteiro de saída que receberá a instância inicializada.
 * arena:   arena onde a estrutura e metadados de montagem serão alocados.
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG para argumentos nulos ou
 * GRIM_ERR_OUT_OF_MEMORY se a arena não tiver espaço suficiente.
 */
[[nodiscard]] GRIM_API GrimError grim_vfs_init(GrimVfs **out_vfs, GrimArena *arena);

/*
 * Fecha todos os descritores de arquivo abertos pelas camadas montadas (ex.: .pak).
 * Não libera a memória da arena.
 *
 * vfs: instância do VFS.
 */
GRIM_API void grim_vfs_shutdown(GrimVfs *vfs);

/*
 * Monta um diretório do disco como camada do VFS.
 *
 * vfs:     instância do VFS.
 * rootdir: caminho base do diretório (ex.: "assets").
 *
 * Retorna GRIM_OK em sucesso ou o erro correspondente.
 */
[[nodiscard]] GRIM_API GrimError grim_vfs_mount_dir(GrimVfs *vfs, const char *rootdir);

/*
 * Monta um arquivo .pak como camada do VFS, carregando apenas o índice na arena.
 * Os dados dos arquivos são lidos sob demanda via seek/read.
 *
 * vfs:      instância do VFS.
 * pak_path: caminho para o arquivo .pak no disco.
 *
 * Retorna GRIM_OK em sucesso ou erro de I/O / formato inválido / OOM.
 */
[[nodiscard]] GRIM_API GrimError grim_vfs_mount_pak(GrimVfs *vfs, const char *pak_path);

/*
 * Monta uma tabela de arquivos já residentes em memória (ex.: gerada com #embed).
 *
 * vfs:     instância do VFS.
 * entries: array de entradas GrimEmbedEntry (não precisa copiar os bytes).
 * count:   quantidade de entradas no array.
 *
 * Retorna GRIM_OK em sucesso ou o erro correspondente.
 */
[[nodiscard]] GRIM_API GrimError grim_vfs_mount_memory(
    GrimVfs *vfs,
    const GrimEmbedEntry *entries,
    size_t count
);

/*
 * Verifica se um caminho virtual existe em alguma das camadas montadas.
 *
 * vfs:  instância do VFS.
 * path: caminho virtual normalizado (ex.: "sprites/player.png").
 *
 * Retorna true se encontrado em qualquer camada, false caso contrário.
 */
[[nodiscard]] GRIM_API bool grim_vfs_exists(const GrimVfs *vfs, const char *path);

/*
 * Lê todo o conteúdo de um arquivo virtual para dentro da arena informada.
 * Busca nas camadas da mais recente para a mais antiga (LIFO).
 *
 * vfs:   instância do VFS.
 * path:  caminho virtual (ex.: "data/config.bin").
 * arena: arena onde os bytes lidos serão alocados.
 *
 * Retorna GrimFileResult com data/size em sucesso ou o erro correspondente.
 */
[[nodiscard]] GRIM_API GrimFileResult grim_vfs_read_all(
    const GrimVfs *vfs,
    const char *path,
    GrimArena *arena
);

/*
 * Empacota uma lista de arquivos em um único arquivo .pak no formato nativo
 * da Grimoire. Útil para testes e ferramentas de build/empacotamento.
 *
 * out_pak_path: caminho de destino do arquivo .pak.
 * entries:      entradas (path virtual + dados em memória) a gravar.
 * count:        quantidade de entradas.
 *
 * Retorna GRIM_OK em sucesso ou o erro de I/O correspondente.
 */
[[nodiscard]] GRIM_API GrimError grim_pak_write_file(
    const char *out_pak_path,
    const GrimEmbedEntry *entries,
    size_t count
);

#include <stdio.h>
#include <string.h>

#include "grim/arena.h"
#include "grim/panic.h"
#include "grim/vfs.h"

int main(void) {
    GrimArena arena = {};
    GRIM_ASSERT(grim_arena_init(&arena, 64 * 1024) == GRIM_OK, "Falha ao criar arena");

    /* 1. Cria um .pak temporário com dois arquivos */
    const char *msg_base = "vindo_do_pak";
    const char *msg_only_pak = "exclusivo_do_pak";
    GrimEmbedEntry pak_entries[] = {
        { .path = "config/game.txt", .data = (const uint8_t *)msg_base, .size = strlen(msg_base) },
        { .path = "data/secret.txt", .data = (const uint8_t *)msg_only_pak, .size = strlen(msg_only_pak) },
    };
    GRIM_ASSERT(
        grim_pak_write_file("test_assets.pak", pak_entries, 2) == GRIM_OK,
        "Falha ao gravar test_assets.pak"
    );

    /* 2. Cria um arquivo em memória que sobrescreve config/game.txt */
    const char *msg_override = "sobrescrito_em_memoria";
    GrimEmbedEntry mem_entries[] = {
        { .path = "config/game.txt", .data = (const uint8_t *)msg_override, .size = strlen(msg_override) },
    };

    /* 3. Inicializa VFS e monta .pak primeiro, depois memória (LIFO) */
    GrimVfs *vfs = nullptr;
    GRIM_ASSERT(grim_vfs_init(&vfs, &arena) == GRIM_OK, "Falha ao iniciar VFS");
    GRIM_ASSERT(grim_vfs_mount_pak(vfs, "test_assets.pak") == GRIM_OK, "Falha ao montar .pak");
    GRIM_ASSERT(grim_vfs_mount_memory(vfs, mem_entries, 1) == GRIM_OK, "Falha ao montar memoria");

    GRIM_ASSERT(grim_vfs_exists(vfs, "config/game.txt"), "config/game.txt deveria existir");
    GRIM_ASSERT(grim_vfs_exists(vfs, "data/secret.txt"), "data/secret.txt deveria existir");
    GRIM_ASSERT(!grim_vfs_exists(vfs, "nao_existe.txt"), "nao_existe.txt nao deveria existir");

    /* 4. config/game.txt deve vir da camada de memória (maior prioridade) */
    GrimFileResult r1 = grim_vfs_read_all(vfs, "config/game.txt", &arena);
    GRIM_ASSERT(r1.ok, "Falha ao ler config/game.txt");
    GRIM_ASSERT(r1.value.size == strlen(msg_override), "Tamanho inesperado para override");
    GRIM_ASSERT(memcmp(r1.value.data, msg_override, r1.value.size) == 0, "Override LIFO falhou");

    /* 5. data/secret.txt deve cair para a camada do .pak */
    GrimFileResult r2 = grim_vfs_read_all(vfs, "data/secret.txt", &arena);
    GRIM_ASSERT(r2.ok, "Falha ao ler data/secret.txt");
    GRIM_ASSERT(r2.value.size == strlen(msg_only_pak), "Tamanho inesperado para .pak");
    GRIM_ASSERT(memcmp(r2.value.data, msg_only_pak, r2.value.size) == 0, "Conteudo do .pak incorreto");

    grim_vfs_shutdown(vfs);
    remove("test_assets.pak");
    grim_arena_destroy(&arena);
    return 0;
}

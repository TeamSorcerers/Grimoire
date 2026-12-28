#pragma once

#include <stddef.h>
#include <stdio.h>

#include "grim/api.h"

/*
 * Abre um arquivo de forma portável e sem avisos de deprecation no Windows/MSVC.
 *
 * path: caminho do arquivo a ser aberto.
 * mode: modo de abertura padrão C (ex.: "rb", "wb", "ab").
 *
 * Retorna o ponteiro FILE* aberto ou nullptr em caso de erro ou argumento nulo.
 */
GRIM_API FILE *grim_fopen(const char *path, const char *mode);

/*
 * Copia uma string para dst garantindo terminação nula e sem ultrapassar
 * dst_size bytes.
 *
 * dst:      buffer de destino.
 * dst_size: capacidade total de dst em bytes (incluindo o '\0').
 * src:      string de origem terminada em nulo.
 *
 * Retorna a quantidade de bytes copiados (sem contar o '\0').
 */
GRIM_API size_t grim_str_copy(char *dst, size_t dst_size, const char *src);

/*
 * Cria um diretório caso ele ainda não exista.
 *
 * dir: caminho do diretório.
 *
 * Retorna true em sucesso ou se o diretório já existir; false em caso de erro.
 */
GRIM_API bool grim_mkdir_p(const char *dir);

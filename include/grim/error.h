#pragma once

#include <stdint.h>

#include "grim/api.h"

/* Códigos de erro retornados pelas funções da engine. */
typedef enum : uint8_t {
    GRIM_OK = 0,
    GRIM_ERR_IO_READ,
    GRIM_ERR_IO_WRITE,
    GRIM_ERR_INVALID_ARG,
    GRIM_ERR_IO_NOT_FOUND,
    GRIM_ERR_BACKEND_FAIL,
    GRIM_ERR_OUT_OF_MEMORY,
    GRIM_ERR_DECODE_FAILED,
    GRIM_ERR_INVALID_HANDLE,
    GRIM_ERR_FILE_NOT_FOUND,
} GrimError;

/*
 * Converte um código GrimError para seu nome legível em string estática.
 *
 * err: código de erro a ser traduzido.
 *
 * Retorna uma string constante terminada em nulo. Caso o valor não corresponda
 * a nenhum erro conhecido, retorna "UNKNOWN_ERROR".
 */
GRIM_API const char *grim_error_str(GrimError err);

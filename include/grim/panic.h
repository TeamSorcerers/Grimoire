#pragma once

#include "grim/api.h"

/*
 * Registra uma mensagem fatal de erro e encerra imediatamente a execução.
 * Em builds de debug (NDEBUG não definido) aciona um trap no debugger antes de
 * chamar abort(). Não deve ser chamada diretamente; use GRIM_PANIC ou GRIM_ASSERT.
 *
 * file: caminho do arquivo onde ocorreu a falha.
 * line: número da linha da falha.
 * fmt:  string de formato compatível com printf.
 * ...:  argumentos usados na formatação de fmt.
 */
[[noreturn]] GRIM_API void grim_panic_impl(const char *file, int line, const char *fmt, ...);

/* Aciona um panic registrando automaticamente o arquivo e a linha da chamada. */
#define GRIM_PANIC(fmt, ...)     grim_panic_impl(__FILE__, __LINE__, (fmt) __VA_OPT__(,) __VA_ARGS__)

/*
 * Verifica uma invariante obrigatória. Se cond for falsa, aciona GRIM_PANIC com
 * a expressão que falhou e a mensagem formatada.
 */
#define GRIM_ASSERT(cond, fmt, ...)                                          do {                                                                         if (!(cond)) {                                                               GRIM_PANIC("Assertion failed (" #cond "): " fmt __VA_OPT__(,) __VA_ARGS__);         }                                                                    } while (0)

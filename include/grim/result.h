#pragma once

#include <stddef.h>

#include "grim/error.h"
#include "grim/panic.h"

/*
 * Declara uma struct de resultado contendo um valor de sucesso (ValueType) ou
 * um código de erro (GrimError). O campo ok indica qual membro da union é válido.
 */
#define GRIM_DEFINE_RESULT(Name, ValueType)     typedef struct {                                bool ok;                                    union {                                         ValueType value;                            GrimError err;                          };                                      } Name

/*
 * Declara uma struct opcional contendo um valor de tipo ValueType.
 * O campo has_value indica se value possui dados válidos.
 */
#define GRIM_DEFINE_OPTION(Name, ValueType)     typedef struct {                                bool has_value;                             ValueType value;                        } Name

/* Construtores de Result e Option. */
#define GRIM_OK_VAL(ResType, val)    ((ResType){ .ok = true,  .value = (val) })
#define GRIM_ERR_VAL(ResType, error) ((ResType){ .ok = false, .err = (error) })

#define GRIM_SOME(OptType, val)      ((OptType){ .has_value = true,  .value = (val) })
#define GRIM_NONE(OptType)           ((OptType){ .has_value = false })

/* Predicados de checagem de estado. */
#define GRIM_IS_OK(res)              ((res).ok)
#define GRIM_IS_ERR(res)             (!(res).ok)
#define GRIM_IS_SOME(opt)            ((opt).has_value)
#define GRIM_IS_NONE(opt)            (!(opt).has_value)

/*
 * Avalia res_expr. Em caso de erro, retorna imediatamente o GrimError da função
 * atual; em caso de sucesso, atribui o valor extraído a out_var.
 */
#define GRIM_TRY(res_expr, out_var)                do {                                               typeof(res_expr) _r = (res_expr);              if (!_r.ok) {                                      return _r.err;                             }                                              (out_var) = _r.value;                      } while (0)

/*
 * Semelhante a GRIM_TRY, mas propaga o erro embrulhado no tipo Result ResType
 * esperado pela função atual.
 */
#define GRIM_TRY_RES(ResType, res_expr, out_var)      do {                                                  typeof(res_expr) _r = (res_expr);                 if (!_r.ok) {                                         return GRIM_ERR_VAL(ResType, _r.err);         }                                                 (out_var) = _r.value;                         } while (0)

/*
 * Extrai o valor de res_expr para out_var. Caso contenha erro, aciona GRIM_PANIC
 * com a descrição do erro.
 */
#define GRIM_UNWRAP_INTO(res_expr, out_var)                              do {                                                                     typeof(res_expr) _r = (res_expr);                                    if (!_r.ok) {                                                            GRIM_PANIC("Unwrap failed: %s", grim_error_str(_r.err));         }                                                                    (out_var) = _r.value;                                            } while (0)

/* Extrai o valor de res_expr para out_var, ou usa fallback caso haja erro. */
#define GRIM_UNWRAP_OR(res_expr, fallback, out_var)     do {                                                    typeof(res_expr) _r = (res_expr);                   (out_var) = _r.ok ? _r.value : (fallback);      } while (0)

/*
 * Extrai o valor de opt_expr para out_var. Caso esteja vazio (None), aciona
 * GRIM_PANIC.
 */
#define GRIM_UNWRAP_OPT_INTO(opt_expr, out_var)              do {                                                         typeof(opt_expr) _o = (opt_expr);                        if (!_o.has_value) {                                         GRIM_PANIC("Unwrap failed: Option is None");         }                                                        (out_var) = _o.value;                                } while (0)

/* Extrai o valor de opt_expr para out_var, ou usa fallback caso esteja vazio. */
#define GRIM_UNWRAP_OPT_OR(opt_expr, fallback, out_var)      do {                                                         typeof(opt_expr) _o = (opt_expr);                        (out_var) = _o.has_value ? _o.value : (fallback);    } while (0)

/* Resultados pré-definidos para tipos comuns usados em toda a engine. */
GRIM_DEFINE_RESULT(GrimBoolResult, bool);
GRIM_DEFINE_RESULT(GrimI32Result, int32_t);
GRIM_DEFINE_RESULT(GrimU32Result, uint32_t);
GRIM_DEFINE_RESULT(GrimI64Result, int64_t);
GRIM_DEFINE_RESULT(GrimU64Result, uint64_t);
GRIM_DEFINE_RESULT(GrimF32Result, float);
GRIM_DEFINE_RESULT(GrimF64Result, double);
GRIM_DEFINE_RESULT(GrimSizeResult, size_t);
GRIM_DEFINE_RESULT(GrimPtrResult, void *);

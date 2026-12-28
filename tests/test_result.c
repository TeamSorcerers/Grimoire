#include "grim/panic.h"
#include "grim/result.h"

GRIM_DEFINE_OPTION(IntOption, int32_t);

static GrimI32Result safe_div(int32_t a, int32_t b) {
    if (b == 0) {
        return GRIM_ERR_VAL(GrimI32Result, GRIM_ERR_INVALID_ARG);
    }
    return GRIM_OK_VAL(GrimI32Result, a / b);
}

static GrimError propagate_error(int32_t b) {
    int32_t q = 0;
    GRIM_TRY(safe_div(10, b), q);
    (void)q;
    return GRIM_OK;
}

static GrimI32Result propagate_result(int32_t b) {
    int32_t q = 0;
    GRIM_TRY_RES(GrimI32Result, safe_div(20, b), q);
    return GRIM_OK_VAL(GrimI32Result, q + 1);
}

int main(void) {
    int32_t value = 0;

    GrimI32Result ok = safe_div(20, 4);
    GRIM_ASSERT(GRIM_IS_OK(ok), "Deveria ser OK");
    GRIM_UNWRAP_INTO(ok, value);
    GRIM_ASSERT(value == 5, "Esperado 5, obtido %d", value);

    GrimI32Result bad = safe_div(10, 0);
    GRIM_ASSERT(GRIM_IS_ERR(bad) && bad.err == GRIM_ERR_INVALID_ARG, "Divisao por zero deveria falhar");

    GRIM_UNWRAP_OR(bad, -1, value);
    GRIM_ASSERT(value == -1, "Fallback esperado -1, obtido %d", value);

    GRIM_ASSERT(propagate_error(2) == GRIM_OK, "GRIM_TRY deveria retornar GRIM_OK");
    GRIM_ASSERT(propagate_error(0) == GRIM_ERR_INVALID_ARG, "GRIM_TRY deveria propagar INVALID_ARG");

    GrimI32Result prop_ok = propagate_result(4);
    GRIM_ASSERT(GRIM_IS_OK(prop_ok) && prop_ok.value == 6, "GRIM_TRY_RES esperado 6");
    GrimI32Result prop_err = propagate_result(0);
    GRIM_ASSERT(GRIM_IS_ERR(prop_err) && prop_err.err == GRIM_ERR_INVALID_ARG, "GRIM_TRY_RES deveria propagar erro");

    IntOption some = GRIM_SOME(IntOption, 42);
    IntOption none = GRIM_NONE(IntOption);
    GRIM_ASSERT(GRIM_IS_SOME(some) && GRIM_IS_NONE(none), "Predicados de Option incorretos");

    GRIM_UNWRAP_OPT_INTO(some, value);
    GRIM_ASSERT(value == 42, "Option Some deveria ser 42");
    GRIM_UNWRAP_OPT_OR(none, 99, value);
    GRIM_ASSERT(value == 99, "Option None deveria usar fallback 99");

    return 0;
}

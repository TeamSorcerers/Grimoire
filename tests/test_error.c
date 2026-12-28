#include <string.h>

#include "grim/error.h"
#include "grim/panic.h"

int main(void) {
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_OK), "OK") == 0, "GRIM_OK incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_OUT_OF_MEMORY), "OUT_OF_MEMORY") == 0, "OUT_OF_MEMORY incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_INVALID_ARG), "INVALID_ARG") == 0, "INVALID_ARG incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_INVALID_HANDLE), "INVALID_HANDLE") == 0, "INVALID_HANDLE incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_IO_NOT_FOUND), "IO_NOT_FOUND") == 0, "IO_NOT_FOUND incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_IO_READ), "IO_READ") == 0, "IO_READ incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_DECODE_FAILED), "DECODE_FAILED") == 0, "DECODE_FAILED incorreto");
    GRIM_ASSERT(strcmp(grim_error_str(GRIM_ERR_BACKEND_FAIL), "BACKEND_FAIL") == 0, "BACKEND_FAIL incorreto");
    GRIM_ASSERT(strcmp(grim_error_str((GrimError)255), "UNKNOWN_ERROR") == 0, "Erro desconhecido incorreto");
    return 0;
}

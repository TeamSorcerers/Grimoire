#include "grim/error.h"

const char *grim_error_str(GrimError err) {
    switch (err) {
        case GRIM_OK:                 return "OK";
        case GRIM_ERR_IO_READ:        return "IO_READ";
        case GRIM_ERR_INVALID_ARG:    return "INVALID_ARG";
        case GRIM_ERR_IO_NOT_FOUND:   return "IO_NOT_FOUND";
        case GRIM_ERR_BACKEND_FAIL:   return "BACKEND_FAIL";
        case GRIM_ERR_DECODE_FAILED:  return "DECODE_FAILED";
        case GRIM_ERR_OUT_OF_MEMORY:  return "OUT_OF_MEMORY";
        case GRIM_ERR_INVALID_HANDLE: return "INVALID_HANDLE";
        case GRIM_ERR_IO_WRITE:       return "GRIM_ERR_IO_WRITE";
        case GRIM_ERR_FILE_NOT_FOUND: return "GRIM_ERR_FILE_NOT_FOUND";
    }
    
    return "UNKNOWN_ERROR";
}

#include "grim/compat.h"

#include <errno.h>
#include <string.h>

#if defined(_WIN32)
    #include <direct.h>
#else
    #include <sys/stat.h>
#endif

FILE *grim_fopen(const char *path, const char *mode) {
    if (!path || !mode) {
        return nullptr;
    }
#if defined(_WIN32)
    FILE *file = nullptr;
    if (fopen_s(&file, path, mode) != 0) {
        return nullptr;
    }
    return file;
#else
    return fopen(path, mode);
#endif
}

size_t grim_str_copy(char *dst, size_t dst_size, const char *src) {
    if (!dst || dst_size == 0) {
        return 0;
    }
    if (!src) {
        dst[0] = '\0';
        return 0;
    }

    size_t len = strlen(src);
    if (len >= dst_size) {
        len = dst_size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
    return len;
}

bool grim_mkdir_p(const char *dir) {
    if (!dir || dir[0] == '\0') {
        return true;
    }
#if defined(_WIN32)
    return _mkdir(dir) == 0 || errno == EEXIST;
#else
    return mkdir(dir, 0755) == 0 || errno == EEXIST;
#endif
}

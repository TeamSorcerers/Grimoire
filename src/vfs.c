#include "grim/vfs.h"
#include "grim/compat.h"

#include <stdio.h>
#include <string.h>

constexpr size_t VFS_PATH_MAX = 512;

typedef enum {
    MOUNT_DIR = 0,
    MOUNT_PAK,
    MOUNT_MEMORY,
} MountKind;

typedef struct {
    uint64_t path_hash;
    uint64_t offset;
    uint64_t size;
    char *path;
} PakIndexEntry;

typedef struct {
    MountKind kind;
    union {
        struct {
            char rootdir[VFS_PATH_MAX];
        } dir;
        struct {
            FILE *file;
            PakIndexEntry *entries;
            uint32_t entry_count;
        } pak;
        struct {
            const GrimEmbedEntry *entries;
            size_t count;
        } mem;
    } as;
} VfsMount;

struct GrimVfs {
    GrimArena *arena;
    VfsMount mounts[GRIM_VFS_MAX_MOUNTS];
    size_t mount_count;
};

/* Hash FNV-1a 64-bit para busca rápida no índice do .pak. */
static uint64_t hash_path(const char *path) {
    uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char *p = (const unsigned char *)path; *p != '\0'; p++) {
        hash ^= (uint64_t)(*p);
        hash *= 1099511628211ULL;
    }
    return hash;
}

static bool join_path(char *out, size_t out_size, const char *root, const char *rel) {
    if (!root || !rel || out_size == 0) {
        return false;
    }
    size_t rlen = strlen(root);
    bool has_sep = (rlen > 0 && (root[rlen - 1] == '/' || root[rlen - 1] == '\\'));
    int n = snprintf(out, out_size, "%s%s%s", root, has_sep ? "" : "/", rel);
    return n >= 0 && (size_t)n < out_size;
}

static GrimFileResult read_file_from_disk(const char *full_path, GrimArena *arena) {
    FILE *f = grim_fopen(full_path, "rb");
    if (!f) {
        return GRIM_ERR_VAL(GrimFileResult, GRIM_ERR_FILE_NOT_FOUND);
    }

    fseek(f, 0, SEEK_END);
    long raw_size = ftell(f);
    if (raw_size < 0) {
        fclose(f);
        return GRIM_ERR_VAL(GrimFileResult, GRIM_ERR_IO_READ);
    }
    size_t size = (size_t)raw_size;
    fseek(f, 0, SEEK_SET);

    uint8_t *buf = nullptr;
    if (size > 0) {
        GrimPtrResult alloc_res = grim_arena_alloc(arena, size, GRIM_DEFAULT_ALIGN);
        if (GRIM_IS_ERR(alloc_res)) {
            fclose(f);
            return GRIM_ERR_VAL(GrimFileResult, alloc_res.err);
        }
        buf = (uint8_t *)alloc_res.value;
        size_t read_bytes = fread(buf, 1, size, f);
        if (read_bytes != size) {
            fclose(f);
            return GRIM_ERR_VAL(GrimFileResult, GRIM_ERR_IO_READ);
        }
    }

    fclose(f);
    return GRIM_OK_VAL(GrimFileResult, ((GrimFileData){ .data = buf, .size = size }));
}

static const PakIndexEntry *find_in_pak(const VfsMount *m, const char *path) {
    uint64_t h = hash_path(path);
    for (uint32_t i = 0; i < m->as.pak.entry_count; i++) {
        const PakIndexEntry *e = &m->as.pak.entries[i];
        if (e->path_hash == h && strcmp(e->path, path) == 0) {
            return e;
        }
    }
    return nullptr;
}

static const GrimEmbedEntry *find_in_memory(const VfsMount *m, const char *path) {
    for (size_t i = 0; i < m->as.mem.count; i++) {
        const GrimEmbedEntry *e = &m->as.mem.entries[i];
        if (e->path && strcmp(e->path, path) == 0) {
            return e;
        }
    }
    return nullptr;
}

GrimError grim_vfs_init(GrimVfs **out_vfs, GrimArena *arena) {
    if (!out_vfs || !arena) {
        return GRIM_ERR_INVALID_ARG;
    }

    void *raw = nullptr;
    GRIM_TRY(grim_arena_alloc_zero(arena, sizeof(GrimVfs), alignof(GrimVfs)), raw);

    GrimVfs *vfs = (GrimVfs *)raw;
    vfs->arena = arena;
    *out_vfs = vfs;
    return GRIM_OK;
}

void grim_vfs_shutdown(GrimVfs *vfs) {
    if (!vfs) {
        return;
    }
    for (size_t i = 0; i < vfs->mount_count; i++) {
        if (vfs->mounts[i].kind == MOUNT_PAK && vfs->mounts[i].as.pak.file) {
            fclose(vfs->mounts[i].as.pak.file);
            vfs->mounts[i].as.pak.file = nullptr;
        }
    }
    vfs->mount_count = 0;
}

GrimError grim_vfs_mount_dir(GrimVfs *vfs, const char *rootdir) {
    if (!vfs || !rootdir || rootdir[0] == '\0') {
        return GRIM_ERR_INVALID_ARG;
    }
    if (vfs->mount_count >= GRIM_VFS_MAX_MOUNTS) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }

    VfsMount *m = &vfs->mounts[vfs->mount_count++];
    m->kind = MOUNT_DIR;
    grim_str_copy(m->as.dir.rootdir, sizeof(m->as.dir.rootdir), rootdir);
    return GRIM_OK;
}

GrimError grim_vfs_mount_pak(GrimVfs *vfs, const char *pak_path) {
    if (!vfs || !pak_path || pak_path[0] == '\0') {
        return GRIM_ERR_INVALID_ARG;
    }
    if (vfs->mount_count >= GRIM_VFS_MAX_MOUNTS) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }

    FILE *f = grim_fopen(pak_path, "rb");
    if (!f) {
        return GRIM_ERR_FILE_NOT_FOUND;
    }

    uint32_t header[3] = {};
    if (fread(header, sizeof(uint32_t), 3, f) != 3) {
        fclose(f);
        return GRIM_ERR_IO_READ;
    }

    if (header[0] != GRIM_PAK_MAGIC || header[1] != GRIM_PAK_VERSION) {
        fclose(f);
        return GRIM_ERR_INVALID_ARG;
    }

    uint32_t count = header[2];
    PakIndexEntry *entries = nullptr;

    if (count > 0) {
        GrimPtrResult arr_res = grim_arena_alloc_zero(
            vfs->arena,
            (size_t)count * sizeof(PakIndexEntry),
            alignof(PakIndexEntry)
        );
        if (GRIM_IS_ERR(arr_res)) {
            fclose(f);
            return arr_res.err;
        }
        entries = (PakIndexEntry *)arr_res.value;

        for (uint32_t i = 0; i < count; i++) {
            uint64_t hash = 0;
            uint64_t offset = 0;
            uint64_t size = 0;
            uint32_t path_len = 0;

            if (fread(&hash, sizeof(hash), 1, f) != 1 ||
                fread(&offset, sizeof(offset), 1, f) != 1 ||
                fread(&size, sizeof(size), 1, f) != 1 ||
                fread(&path_len, sizeof(path_len), 1, f) != 1) {
                fclose(f);
                return GRIM_ERR_IO_READ;
            }

            if (path_len == 0 || path_len >= VFS_PATH_MAX) {
                fclose(f);
                return GRIM_ERR_INVALID_ARG;
            }

            GrimPtrResult path_res = grim_arena_alloc(vfs->arena, (size_t)path_len + 1, 1);
            if (GRIM_IS_ERR(path_res)) {
                fclose(f);
                return path_res.err;
            }

            char *path_buf = (char *)path_res.value;
            if (fread(path_buf, 1, path_len, f) != path_len) {
                fclose(f);
                return GRIM_ERR_IO_READ;
            }
            path_buf[path_len] = '\0';

            entries[i] = (PakIndexEntry){
                .path_hash = hash,
                .offset = offset,
                .size = size,
                .path = path_buf,
            };
        }
    }

    VfsMount *m = &vfs->mounts[vfs->mount_count++];
    m->kind = MOUNT_PAK;
    m->as.pak.file = f;
    m->as.pak.entries = entries;
    m->as.pak.entry_count = count;
    return GRIM_OK;
}

GrimError grim_vfs_mount_memory(
    GrimVfs *vfs,
    const GrimEmbedEntry *entries,
    size_t count
) {
    if (!vfs || (!entries && count > 0)) {
        return GRIM_ERR_INVALID_ARG;
    }
    if (vfs->mount_count >= GRIM_VFS_MAX_MOUNTS) {
        return GRIM_ERR_OUT_OF_MEMORY;
    }

    VfsMount *m = &vfs->mounts[vfs->mount_count++];
    m->kind = MOUNT_MEMORY;
    m->as.mem.entries = entries;
    m->as.mem.count = count;
    return GRIM_OK;
}

bool grim_vfs_exists(const GrimVfs *vfs, const char *path) {
    if (!vfs || !path || path[0] == '\0') {
        return false;
    }

    for (size_t i = vfs->mount_count; i > 0; i--) {
        const VfsMount *m = &vfs->mounts[i - 1];
        switch (m->kind) {
            case MOUNT_DIR: {
                char full[VFS_PATH_MAX] = {};
                if (join_path(full, sizeof(full), m->as.dir.rootdir, path)) {
                    FILE *f = grim_fopen(full, "rb");
                    if (f) {
                        fclose(f);
                        return true;
                    }
                }
                break;
            }
            case MOUNT_PAK:
                if (find_in_pak(m, path)) {
                    return true;
                }
                break;
            case MOUNT_MEMORY:
                if (find_in_memory(m, path)) {
                    return true;
                }
                break;
        }
    }

    return false;
}

GrimFileResult grim_vfs_read_all(
    const GrimVfs *vfs,
    const char *path,
    GrimArena *arena
) {
    if (!vfs || !path || path[0] == '\0' || !arena) {
        return GRIM_ERR_VAL(GrimFileResult, GRIM_ERR_INVALID_ARG);
    }

    for (size_t i = vfs->mount_count; i > 0; i--) {
        const VfsMount *m = &vfs->mounts[i - 1];
        switch (m->kind) {
            case MOUNT_DIR: {
                char full[VFS_PATH_MAX] = {};
                if (join_path(full, sizeof(full), m->as.dir.rootdir, path)) {
                    GrimFileResult res = read_file_from_disk(full, arena);
                    if (res.ok || res.err != GRIM_ERR_FILE_NOT_FOUND) {
                        return res;
                    }
                }
                break;
            }
            case MOUNT_PAK: {
                const PakIndexEntry *e = find_in_pak(m, path);
                if (!e) {
                    break;
                }
                uint8_t *buf = nullptr;
                if (e->size > 0) {
                    GrimPtrResult alloc_res = grim_arena_alloc(arena, (size_t)e->size, GRIM_DEFAULT_ALIGN);
                    if (GRIM_IS_ERR(alloc_res)) {
                        return GRIM_ERR_VAL(GrimFileResult, alloc_res.err);
                    }
                    buf = (uint8_t *)alloc_res.value;
                    if (fseek(m->as.pak.file, (long)e->offset, SEEK_SET) != 0 ||
                        fread(buf, 1, (size_t)e->size, m->as.pak.file) != (size_t)e->size) {
                        return GRIM_ERR_VAL(GrimFileResult, GRIM_ERR_IO_READ);
                    }
                }
                return GRIM_OK_VAL(GrimFileResult, ((GrimFileData){ .data = buf, .size = (size_t)e->size }));
            }
            case MOUNT_MEMORY: {
                const GrimEmbedEntry *e = find_in_memory(m, path);
                if (!e) {
                    break;
                }
                uint8_t *buf = nullptr;
                if (e->size > 0) {
                    GrimPtrResult alloc_res = grim_arena_alloc(arena, e->size, GRIM_DEFAULT_ALIGN);
                    if (GRIM_IS_ERR(alloc_res)) {
                        return GRIM_ERR_VAL(GrimFileResult, alloc_res.err);
                    }
                    buf = (uint8_t *)alloc_res.value;
                    memcpy(buf, e->data, e->size);
                }
                return GRIM_OK_VAL(GrimFileResult, ((GrimFileData){ .data = buf, .size = e->size }));
            }
        }
    }

    return GRIM_ERR_VAL(GrimFileResult, GRIM_ERR_FILE_NOT_FOUND);
}

GrimError grim_pak_write_file(
    const char *out_pak_path,
    const GrimEmbedEntry *entries,
    size_t count
) {
    if (!out_pak_path || (!entries && count > 0)) {
        return GRIM_ERR_INVALID_ARG;
    }

    FILE *f = grim_fopen(out_pak_path, "wb");
    if (!f) {
        return GRIM_ERR_IO_WRITE;
    }

    uint32_t header[3] = {
        GRIM_PAK_MAGIC,
        GRIM_PAK_VERSION,
        (uint32_t)count,
    };
    if (fwrite(header, sizeof(uint32_t), 3, f) != 3) {
        fclose(f);
        return GRIM_ERR_IO_WRITE;
    }

    /* Calcula onde começa o payload logo após a tabela de índices. */
    uint64_t data_offset = sizeof(header);
    for (size_t i = 0; i < count; i++) {
        size_t plen = strlen(entries[i].path);
        data_offset += sizeof(uint64_t) * 3 + sizeof(uint32_t) + plen;
    }

    for (size_t i = 0; i < count; i++) {
        const GrimEmbedEntry *e = &entries[i];
        uint64_t hash = hash_path(e->path);
        uint64_t size = (uint64_t)e->size;
        uint32_t path_len = (uint32_t)strlen(e->path);

        if (fwrite(&hash, sizeof(hash), 1, f) != 1 ||
            fwrite(&data_offset, sizeof(data_offset), 1, f) != 1 ||
            fwrite(&size, sizeof(size), 1, f) != 1 ||
            fwrite(&path_len, sizeof(path_len), 1, f) != 1 ||
            fwrite(e->path, 1, path_len, f) != path_len) {
            fclose(f);
            return GRIM_ERR_IO_WRITE;
        }
        data_offset += size;
    }

    for (size_t i = 0; i < count; i++) {
        const GrimEmbedEntry *e = &entries[i];
        if (e->size > 0 && fwrite(e->data, 1, e->size, f) != e->size) {
            fclose(f);
            return GRIM_ERR_IO_WRITE;
        }
    }

    fclose(f);
    return GRIM_OK;
}

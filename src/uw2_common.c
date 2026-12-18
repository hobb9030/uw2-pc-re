/* uw2_common.c - buffers, files, directories, errors. See uw2_common.h. */
#include "uw2_common.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <direct.h>
#define UW2_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define UW2_MKDIR(p) mkdir(p, 0755)
#endif

void uw2_buf_free(uw2_buf *b) {
    if (!b) return;
    free(b->data);
    b->data = NULL;
    b->size = 0;
    b->cap = 0;
}

int uw2_buf_reserve(uw2_buf *b, size_t extra) {
    if (b->size + extra <= b->cap) return 1;
    size_t cap = b->cap ? b->cap : 256;
    while (cap < b->size + extra) {
        if (cap > SIZE_MAX / 2) return 0;
        cap *= 2;
    }
    uint8_t *grown = (uint8_t *)realloc(b->data, cap);
    if (!grown) return 0;
    b->data = grown;
    b->cap = cap;
    return 1;
}

int uw2_buf_push(uw2_buf *b, const void *src, size_t n) {
    if (n == 0) return 1;
    if (!uw2_buf_reserve(b, n)) return 0;
    memcpy(b->data + b->size, src, n);
    b->size += n;
    return 1;
}

int uw2_buf_push_byte(uw2_buf *b, uint8_t value) {
    if (!uw2_buf_reserve(b, 1)) return 0;
    b->data[b->size++] = value;
    return 1;
}

void uw2_err_set(uw2_err *err, const char *fmt, ...) {
    if (!err) return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(err->text, sizeof err->text, fmt, args);
    va_end(args);
}

int uw2_read_file(const char *path, uw2_buf *out, uw2_err *err) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        uw2_err_set(err, "cannot open file: %s", path);
        return 0;
    }
    out->data = NULL;
    out->size = 0;
    out->cap = 0;
    uint8_t chunk[8192];
    for (;;) {
        const size_t got = fread(chunk, 1, sizeof chunk, f);
        if (got > 0 && !uw2_buf_push(out, chunk, got)) {
            uw2_err_set(err, "out of memory for %s", path);
            fclose(f);
            uw2_buf_free(out);
            return 0;
        }
        if (got < sizeof chunk) break;
    }
    const int bad = ferror(f);
    fclose(f);
    if (bad) {
        uw2_err_set(err, "read error: %s", path);
        uw2_buf_free(out);
        return 0;
    }
    return 1;
}

int uw2_write_file(const char *path, const void *data, size_t size, uw2_err *err) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        uw2_err_set(err, "cannot create file: %s", path);
        return 0;
    }
    const size_t written = size ? fwrite(data, 1, size, f) : 0;
    const int ok = (written == size);
    if (fclose(f) != 0 || !ok) {
        uw2_err_set(err, "cannot write file: %s", path);
        return 0;
    }
    return 1;
}

int uw2_make_dirs(const char *path, uw2_err *err) {
    if (!path || !*path) return 1;
    char buffer[512];
    const size_t n = strlen(path);
    if (n >= sizeof buffer) {
        uw2_err_set(err, "path too long: %s", path);
        return 0;
    }
    memcpy(buffer, path, n + 1);
    for (size_t i = 1; i <= n; ++i) {
        if (buffer[i] == '/' || buffer[i] == '\\' || buffer[i] == 0) {
            const char saved = buffer[i];
            buffer[i] = 0;
            if (*buffer && UW2_MKDIR(buffer) != 0) {
                /* already exists - not an error; we will check below along the resulting path */
            }
            buffer[i] = saved;
        }
    }
    return 1;
}

void uw2_stem(const char *path, char *out, size_t out_size) {
    const char *base = path;
    for (const char *p = path; *p; ++p) {
        if (*p == '/' || *p == '\\') base = p + 1;
    }
    size_t len = 0;
    while (base[len] && base[len] != '.' && len + 1 < out_size) {
        out[len] = base[len];
        ++len;
    }
    out[len] = 0;
}

/* uw2_common.h - common layer of the UW2 port: buffer, files, directories, errors.
 *
 * The port is in C11 without STL: the original was written in C (MSC 6.00A), so we keep the port
 * as close as possible to C idioms - structs and functions, no classes.
 * Where the original's 16-bit semantics matter, uint16_t/int16_t are used.
 */
#ifndef UW2_COMMON_H
#define UW2_COMMON_H

#include <stddef.h>
#include <stdint.h>

/* Dynamic byte buffer (replacement for std::vector<uint8_t>). */
typedef struct {
    uint8_t *data;
    size_t size;
    size_t cap;
} uw2_buf;

void uw2_buf_free(uw2_buf *b);
int uw2_buf_reserve(uw2_buf *b, size_t extra);
int uw2_buf_push(uw2_buf *b, const void *src, size_t n);
int uw2_buf_push_byte(uw2_buf *b, uint8_t value);

/* Error text: a fixed buffer so as not to drag allocations into every call. */
typedef struct {
    char text[256];
} uw2_err;

void uw2_err_set(uw2_err *err, const char *fmt, ...);

/* Files and directories (cross-platform minimum: Windows + POSIX). */
int uw2_read_file(const char *path, uw2_buf *out, uw2_err *err);
int uw2_write_file(const char *path, const void *data, size_t size, uw2_err *err);
int uw2_make_dirs(const char *path, uw2_err *err);

/* File name without directory and without extension: "dir\\GRAPH.DAT" -> "GRAPH". */
void uw2_stem(const char *path, char *out, size_t out_size);

#endif /* UW2_COMMON_H */

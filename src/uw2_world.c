/* uw2_world.c - new-game world template (archive DATA1.LZW record 15).
 *
 * Addresses and rationale — in the uw2_world.h header and in notes/findings/new-game.md §12.
 */
#include "uw2_world.h"

#include <stdlib.h>
#include <string.h>

#include "uw2_arch.h"

/* Bytes of the hero/fleet record in the image (see uw2_newgame.h). */
#define UW2_WORLD_DS_IMAGE   0x36570u
#define UW2_WORLD_DS_HEROES  0x143Au
#define UW2_WORLD_HERO_BYTES 0x2Au
#define UW2_WORLD_HERO_FLEET 0x24u
#define UW2_WORLD_DS_FLEETS  0x2C08u

int uw2_world_load_record(const uint8_t *record, size_t size, uw2_world *out,
                          uw2_err *err)
{
    if (out == NULL) {
        uw2_err_set(err, "world: no output");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (record == NULL) {
        uw2_err_set(err, "world: no record");
        return 0;
    }
    /* The code (`0x16496` and helpers) reads up to `0x4F40 + 130*20` = 0x5968;
 * the template is 31 177 B — verify that the record is not shorter than needed. */
    if (size < (size_t)UW2_WORLD_OFS_PORTS +
               (size_t)UW2_WORLD_PORT_COUNT * UW2_WORLD_PORT_BYTES) {
        uw2_err_set(err, "world: record %lu B, need at least %lu B",
                    (unsigned long)size,
                    (unsigned long)(UW2_WORLD_OFS_PORTS +
                                    UW2_WORLD_PORT_COUNT * UW2_WORLD_PORT_BYTES));
        return 0;
    }
    out->data = (uint8_t *)malloc(size);
    if (out->data == NULL) {
        uw2_err_set(err, "world: no memory for %lu B", (unsigned long)size);
        return 0;
    }
    memcpy(out->data, record, size);
    out->size = size;
    return 1;
}

int uw2_world_load(const char *archive_path, uw2_world *out, uw2_err *err)
{
    uw2_buf file;
    uw2_archive arch;
    uw2_buf rec;
    int ok = 0;

    if (archive_path == NULL || out == NULL) {
        uw2_err_set(err, "world: empty arguments");
        return 0;
    }
    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    memset(&rec, 0, sizeof rec);
    if (!uw2_read_file(archive_path, &file, err)) {
        return 0;
    }
    if (!uw2_archive_open(file.data, file.size, &arch, err)) {
        uw2_buf_free(&file);
        return 0;
    }
    if ((size_t)UW2_WORLD_ARCH_RECORD >= arch.count) {
        uw2_err_set(err, "%s: no record %u (total %lu)", archive_path,
                    (unsigned)UW2_WORLD_ARCH_RECORD, (unsigned long)arch.count);
    } else if (uw2_archive_extract(file.data, file.size, &arch,
                                   (int)UW2_WORLD_ARCH_RECORD, &rec, err)) {
        ok = uw2_world_load_record(rec.data, rec.size, out, err);
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

void uw2_world_free(uw2_world *w)
{
    if (w == NULL) {
        return;
    }
    free(w->data);
    memset(w, 0, sizeof(*w));
}

unsigned uw2_world_scroll_range(const uw2_world *w)
{
    if (w == NULL || w->data == NULL || w->size <= UW2_WORLD_OFS_SCROLL) {
        return 0u;
    }
    return w->data[UW2_WORLD_OFS_SCROLL];
}

const uint8_t *uw2_world_chart(const uw2_world *w, size_t *len)
{
    if (len != NULL) {
        *len = 0u;
    }
    if (w == NULL || w->data == NULL) {
        return NULL;
    }
    if (w->size < (size_t)UW2_WORLD_OFS_CHART + (size_t)UW2_WORLD_CHART_BYTES) {
        return NULL;
    }
    if (len != NULL) {
        *len = (size_t)UW2_WORLD_CHART_BYTES;
    }
    return w->data + UW2_WORLD_OFS_CHART;
}

int uw2_world_event(const uw2_world *w, unsigned index, uint16_t *x, uint16_t *y,
                    uint8_t *type)
{
    size_t at;

    if (w == NULL || w->data == NULL || index >= UW2_WORLD_EVENT_COUNT) {
        return 0;
    }
    at = (size_t)UW2_WORLD_OFS_EVENTS + (size_t)index * 4u;
    if (at + 4u > w->size || (size_t)UW2_WORLD_OFS_EV_TYPES + index >= w->size) {
        return 0;
    }
    if (x != NULL) {
        *x = (uint16_t)((uint16_t)w->data[at] | ((uint16_t)w->data[at + 1u] << 8));
    }
    if (y != NULL) {
        *y = (uint16_t)((uint16_t)w->data[at + 2u] |
                        ((uint16_t)w->data[at + 3u] << 8));
    }
    if (type != NULL) {
        *type = w->data[UW2_WORLD_OFS_EV_TYPES + index];
    }
    return 1;
}

/* --- map of marked cells (`0x1630A`) ------------------------------- */

/* Map byte for cell (col, row): `si = (col >> 3) + row * 12`
 * (`0x16327…0x16340`), bit — `0x80 >> (col & 7)` (`0x16344…0x1634C`). */
static int chart_byte_index(const uw2_world *w, unsigned col, unsigned row,
                            size_t *out)
{
    size_t at;

    if (w == NULL || w->data == NULL) {
        return 0;
    }
    if (row >= UW2_WORLD_CHART_ROWS || col >= (unsigned)UW2_WORLD_CHART_ROW_BYTES * 8u) {
        return 0;
    }
    at = (size_t)UW2_WORLD_OFS_CHART + (size_t)(col >> 3) +
         (size_t)row * UW2_WORLD_CHART_ROW_BYTES;
    if (at >= w->size) {
        return 0;
    }
    if (out != NULL) {
        *out = at;
    }
    return 1;
}

int uw2_world_chart_bit(const uw2_world *w, unsigned col, unsigned row)
{
    size_t at = 0;

    if (!chart_byte_index(w, col, row, &at)) {
        return 0;
    }
    return (w->data[at] & (uint8_t)(0x80u >> (col & 7u))) != 0u;
}

int uw2_world_chart_open_cell(uw2_world *w, unsigned col, unsigned row)
{
    size_t at = 0;
    const uint8_t bit = (uint8_t)(0x80u >> (col & 7u));

    if (!chart_byte_index(w, col, row, &at)) {
        return 0;
    }
    if ((w->data[at] & bit) != 0u) {
        return 0;
    }
    w->data[at] = (uint8_t)(w->data[at] | bit);
    return 1;
}

unsigned uw2_world_chart_count(const uw2_world *w)
{
    unsigned count = 0;

    if (w == NULL || w->data == NULL) {
        return 0u;
    }
    if (w->size < (size_t)UW2_WORLD_OFS_CHART + UW2_WORLD_CHART_BYTES) {
        return 0u;
    }
    for (size_t i = 0; i < UW2_WORLD_CHART_BYTES; i++) {
        uint8_t byte = w->data[UW2_WORLD_OFS_CHART + i];

        while (byte != 0u) {
            count += (unsigned)(byte & 1u);
            byte = (uint8_t)(byte >> 1);
        }
    }
    return count;
}

unsigned uw2_world_chart_open_start(uw2_world *w)
{
    unsigned count = 0;

    if (w == NULL || w->data == NULL) {
        return 0u;
    }
    if (w->size < (size_t)UW2_WORLD_OFS_CHART + UW2_WORLD_CHART_BYTES) {
        return 0u;
    }
    /* `0x1630E…0x1631D`: zero 0x21C bytes */
    memset(w->data + UW2_WORLD_OFS_CHART, 0, UW2_WORLD_CHART_BYTES);
    /* `0x16322…0x1635E`: rows 8..0x11, columns 4..0x10, `inc [0x1192]` */
    for (unsigned row = UW2_WORLD_START_ROW0; row <= UW2_WORLD_START_ROW1; row++) {
        for (unsigned col = UW2_WORLD_START_COL0; col <= UW2_WORLD_START_COL1; col++) {
            if (uw2_world_chart_open_cell(w, col, row)) {
                count++;
            }
        }
    }
    return count;
}

/* --- sea window (`0x16438`) --------------------------------------------- */

void uw2_world_window_origin(unsigned fleet_x, unsigned fleet_y, unsigned *win_x,
                             unsigned *win_y)
{
    const int band = (int)(fleet_x / UW2_WORLD_WINDOW_BAND) * (int)UW2_WORLD_WINDOW_BAND;
    int x = (int)fleet_x - (int)UW2_WORLD_WINDOW_DX;
    int y = (int)fleet_y - (int)UW2_WORLD_WINDOW_DX;

    if (x < band) {
        x = band;                                  /* 0x1645E: `cmp [118Ah],bx; jge` */
    } else if (band + (int)UW2_WORLD_WINDOW_SPAN <= x) {
        x = band + (int)UW2_WORLD_WINDOW_SPAN;     /* 0x1646A: `lea ax,[bx+2B8h]` */
    }
    if (y < 0) {
        y = 0;                                     /* 0x16477 */
    } else if (y >= (int)UW2_WORLD_WINDOW_MAX_Y) {
        y = (int)UW2_WORLD_WINDOW_MAX_Y;           /* 0x16486 */
    }
    if (win_x != NULL) {
        *win_x = (unsigned)x;
    }
    if (win_y != NULL) {
        *win_y = (unsigned)y;
    }
}

int uw2_world_port_flags(const uw2_world *w, unsigned port, uint8_t *flags)
{
    const size_t at = (size_t)UW2_WORLD_OFS_PORTS +
                      (size_t)port * UW2_WORLD_PORT_BYTES + UW2_WORLD_PORT_FLAGS;

    if (w == NULL || w->data == NULL || port >= UW2_WORLD_PORT_COUNT) {
        return 0;
    }
    if (at >= w->size) {
        return 0;
    }
    if (flags != NULL) {
        *flags = w->data[at];
    }
    return 1;
}

int uw2_world_port_mark_entered(uw2_world *w, unsigned port)
{
    const size_t at = (size_t)UW2_WORLD_OFS_PORTS +
                      (size_t)port * UW2_WORLD_PORT_BYTES + UW2_WORLD_PORT_FLAGS;

    if (w == NULL || w->data == NULL || port >= UW2_WORLD_PORT_COUNT ||
        at >= w->size) {
        return 0;
    }
    if ((w->data[at] & UW2_WORLD_PORT_ENTERED) == UW2_WORLD_PORT_ENTERED) {
        return 0;
    }
    w->data[at] = (uint8_t)(w->data[at] | UW2_WORLD_PORT_ENTERED);
    return 1;
}

unsigned uw2_world_port_count(const uw2_world *w, uint8_t mask)
{
    unsigned count = 0;

    for (unsigned port = 0; port < UW2_WORLD_PORT_COUNT; port++) {
        uint8_t flags = 0;

        if (uw2_world_port_flags(w, port, &flags) && (flags & mask) != 0u) {
            count++;
        }
    }
    return count;
}

int uw2_world_fleet_port(const uw2_world *w, unsigned fleet, uint8_t *port)
{
    const size_t at = (size_t)UW2_WORLD_OFS_FLEETS +
                      (size_t)fleet * UW2_WORLD_FLEET_BYTES + UW2_WORLD_FLEET_PORT;

    if (w == NULL || w->data == NULL || fleet >= UW2_WORLD_FLEET_COUNT ||
        at >= w->size) {
        return 0;
    }
    if (port != NULL) {
        *port = w->data[at];
    }
    return 1;
}

int uw2_world_start_port(const uint8_t *image, size_t size, unsigned hero,
                         unsigned *port, uw2_err *err)
{
    size_t hero_at;
    size_t fleet_at;
    unsigned fleet;

    if (hero >= 6u) {
        uw2_err_set(err, "start port: hero %u outside 0..5", hero);
        return 0;
    }
    hero_at = (size_t)UW2_WORLD_DS_IMAGE + UW2_WORLD_DS_HEROES +
              (size_t)hero * UW2_WORLD_HERO_BYTES + UW2_WORLD_HERO_FLEET;
    if (image == NULL || hero_at >= size) {
        uw2_err_set(err, "start port: no hero record %u", hero);
        return 0;
    }
    fleet = image[hero_at];
    if (fleet >= UW2_WORLD_FLEET_COUNT) {
        uw2_err_set(err, "start port: fleet index %u outside 0..69", fleet);
        return 0;
    }
    fleet_at = (size_t)UW2_WORLD_DS_IMAGE + UW2_WORLD_DS_FLEETS +
               (size_t)fleet * UW2_WORLD_FLEET_BYTES + UW2_WORLD_FLEET_PORT;
    if (fleet_at >= size) {
        uw2_err_set(err, "start port: no fleet record %u", fleet);
        return 0;
    }
    if (port != NULL) {
        *port = image[fleet_at];
    }
    return 1;
}

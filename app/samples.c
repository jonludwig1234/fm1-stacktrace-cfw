/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "fm1_engine_control.h"
#include "fm1_device.h"
#include "instrument.h"
#include "sampledrum.h"
#include "fm_patch.h"
#include "cfw_dsp.h"
#include <string.h>

/* Single bank, no hidden second copy. CRC and a last-written commit word make
 * an interrupted import visibly incomplete. Projects occupy separate sectors.
 * The browser retains/downloads a complete bank before replacing one slot. */
struct sample_entry {
    uint32_t offset, frames, bytes;
    char name[16];
};
struct sample_header_v1 {
    uint32_t magic, version, bytes, crc, commit, rate, reserved[2];
    struct sample_entry entry[16];
    uint8_t padding[32];
};
struct sample_header_v2 {
    uint32_t magic, version, bytes, crc, commit, rate, reserved[2];
    struct sample_entry entry[32];
    uint8_t root_meta[32];
    uint8_t loop_meta[32];
    uint8_t zone_hi[32];
};
static union {
    struct sample_header_v1 v1;
    struct sample_header_v2 v2;
    uint8_t raw[1024];
} header;
_Static_assert(sizeof(struct sample_header_v1) == 512, "sample bank v1 header");
_Static_assert(sizeof(struct sample_header_v2) == 1024, "sample bank v2 header");
static unsigned state, total, position;
static uint32_t checksum, changed_at;
static unsigned hdr_size(void) { return header.v1.version == 2U ? 1024U : 512U; }
static unsigned hdr_slots(void) { return header.v1.version == 2U ? 32U : 16U; }
static const struct sample_entry *slot_entry(unsigned i)
{ return header.v1.version == 2U ? &header.v2.entry[i] : &header.v1.entry[i]; }
static uint32_t crc32(uint32_t crc, unsigned offset, const uint8_t *p, unsigned bytes)
{
    /* Treat the stored CRC and commit word as zero, including split writes. */
    static const uint8_t zero[8] = {0};
    if (offset < 12) {
        unsigned n = bytes < 12 - offset ? bytes : 12 - offset;
        crc = groove_crc32(crc, p, n);
        p += n; offset += n; bytes -= n;
    }
    if (offset < 20 && bytes) {
        unsigned n = bytes < 20 - offset ? bytes : 20 - offset;
        crc = groove_crc32(crc, zero, n);
        p += n; bytes -= n;
    }
    return groove_crc32(crc, p, bytes);
}
static void unbind(void)
{
    fm1_engine_pause();
    cfw_k250_unbind_all();
    groove_samples_stop();
    for (unsigned i = 0; i < SAMPLE_DRUM_PADS; ++i)
        (void)sampledrum_bind(i, NULL, 0, 0, NULL);
    fm1_engine_resume();
}
static int valid(void)
{
    unsigned ver = header.v1.version;
    unsigned is_k250 = header.v1.reserved[0] == 0x3035324BU;
    unsigned hsz = hdr_size();
    if (header.v1.magic != 0x53314d46U || (ver != 1U && ver != 2U) || header.v1.commit ||
        header.v1.rate != 32000U || header.v1.bytes < hsz ||
        header.v1.bytes > GROOVE_SAMPLE_BYTES || (ver == 2U && !is_k250) ||
        (!is_k250 && header.v1.reserved[0]) || header.v1.reserved[1])
        return 0;
    if (!is_k250) {
        for (unsigned i = 0; i < sizeof header.v1.padding; ++i)
            if (header.v1.padding[i])
                return 0;
    }
    unsigned next = hsz;
    unsigned slots = hdr_slots();
    for (unsigned i = 0; i < slots; ++i) {
        const struct sample_entry *s = slot_entry(i);
        if (s->offset != next || s->frames > SAMPLE_DRUM_MAX_FRAMES ||
            (!is_k250 && i >= SAMPLE_DRUM_PADS && (s->frames || s->name[0])) ||
            s->bytes != ((s->frames + 319U) / 320U) * 228U || s->bytes > header.v1.bytes - next ||
            s->name[15] || (ver == 2U && header.v2.zone_hi[i] > 127U))
            return 0;
        for (unsigned n = 0; n < 15; ++n)
            if ((uint8_t)s->name[n] && (s->name[n] < 32 || s->name[n] > 126))
                return 0;
        next += s->bytes;
    }
    return next == header.v1.bytes;
}
static const uint8_t *mapped_data(void)
{
    const uint8_t *mapped = fm1_flash_map(GROOVE_SAMPLE_OFFSET, total);
    if (!mapped)
        return NULL;
    for (unsigned p = hdr_size(); p < total; p += 228U)
        if (mapped[p] != 1 || mapped[p + 1] != 0x45 || mapped[p + 2] != 20 || mapped[p + 3] != 0x5a)
            return NULL;
    return mapped;
}
static int bind(void)
{
    const uint8_t *mapped = mapped_data();
    if (!mapped)
        return GROOVE_PROJECT_INVALID;
    unsigned ver = header.v1.version;
    unsigned is_k250 = header.v1.reserved[0] == 0x3035324BU;
    unsigned slots = hdr_slots();
    fm1_engine_pause();
    cfw_k250_unbind_all();
    for (unsigned i = 0; i < slots; ++i) {
        const struct sample_entry *s = slot_entry(i);
        const uint8_t *slot_ptr = s->frames ? mapped + s->offset : NULL;
        if (i < SAMPLE_DRUM_PADS)
            (void)sampledrum_bind(i, slot_ptr, s->bytes, s->frames, s->name);
        uint8_t root_m = ver == 2U ? header.v2.root_meta[i] : (is_k250 ? header.v1.padding[i] : 60U);
        uint8_t loop_m = ver == 2U ? header.v2.loop_meta[i] : (is_k250 ? header.v1.padding[16U + i] : 0U);
        uint8_t zhi    = ver == 2U ? header.v2.zone_hi[i] : 0U;
        cfw_k250_bind_slot(i, slot_ptr, s->bytes, s->frames, s->name, root_m, loop_m, zhi);
    }
    cfw_k250_bind_commit();
    fm1_engine_resume();
    state = 2;
    return 0;
}
void groove_samples_init(void)
{
    unbind();
    state = total = position = 0;
    checksum = ~0U;
    state = 1;
}
void groove_samples_poll(void)
{
    if (state == 3 && fm1_millis() - changed_at > 10000U)
        groove_samples_cancel();
    if (state != 1)
        return;
    if (!total) {
        if (fm1_flash_size() != GROOVE_FLASH_BYTES) {
            state = 4;
            return;
        }
        int r = fm1_flash_read(GROOVE_SAMPLE_OFFSET, header.raw, sizeof header.v1);
        if (r == FM1_FLASH_BUSY)
            return;
        if (r) {
            state = 4;
            return;
        }
        if (header.v1.magic == 0x53314d46U && header.v1.version == 2U) {
            r = fm1_flash_read(GROOVE_SAMPLE_OFFSET + 512U, header.raw + 512U, 512U);
            if (r == FM1_FLASH_BUSY)
                return;
            if (r) {
                state = 4;
                return;
            }
        }
        if (!valid()) {
            state = 0;
            return;
        }
        total = header.v1.bytes;
    }
    uint8_t bytes[512];
    for (unsigned budget = 0; budget < 8 && position < total; ++budget) {
        unsigned n = total - position;
        if (n > sizeof bytes)
            n = sizeof bytes;
        int r = fm1_flash_read(GROOVE_SAMPLE_OFFSET + position, bytes, n);
        if (r == FM1_FLASH_BUSY) return;
        if (r) {
            state = 4;
            return;
        }
        checksum = crc32(checksum, position, bytes, n);
        position += n;
    }
    if (position == total && (~checksum != header.v1.crc || bind()))
        state = 4;
}
unsigned groove_samples_status(void)
{
    return state;
}
unsigned groove_samples_size(void)
{
    return state == 2 ? total : 0;
}
int groove_samples_begin(unsigned bytes)
{
    if (bytes < sizeof header || bytes > GROOVE_SAMPLE_LIMIT ||
        fm1_flash_size() != GROOVE_FLASH_BYTES)
        return GROOVE_PROJECT_INVALID;
    unbind();
    /* Erase the commit first, before any old sample bytes can be overwritten. */
    groove_edit_record(0, 0, 0);
    fm1_engine_pause();
    fm1_engine_stop();
    fm1_engine_resume();
    int r = fm1_flash_erase(GROOVE_SAMPLE_OFFSET);
    if (r) {
        state = 4;
        return r;
    }
    state = 3;
    total = bytes;
    position = 0;
    checksum = ~0U;
    changed_at = fm1_millis();
    memset(&header, 0, sizeof header);
    return 0;
}
int groove_samples_write(unsigned offset, const uint8_t *data, unsigned bytes)
{
    if (state != 3 || !data || !bytes || bytes > 128 || offset != position ||
        bytes > total - position)
        return GROOVE_PROJECT_INVALID;
    uint8_t copy[128];
    memcpy(copy, data, bytes);
    if (offset < sizeof header) {
        unsigned n = (unsigned)sizeof header - offset;
        if (n > bytes)
            n = bytes;
        memcpy(header.raw + offset, data, n);
        for (unsigned i = 0; i < bytes; ++i)
            if (offset + i >= 16 && offset + i < 20)
                copy[i] = 255;
    }
    /* Requests may straddle a sector. Erase only the as-yet-unwritten sector. */
    unsigned first = offset / 4096U, last = (offset + bytes - 1U) / 4096U;
    int r = 0;
    if (offset && !(offset % 4096U))
        r = fm1_flash_erase(GROOVE_SAMPLE_OFFSET + first * 4096U);
    if (!r && last != first)
        r = fm1_flash_erase(GROOVE_SAMPLE_OFFSET + last * 4096U);
    if (!r)
        r = fm1_flash_write(GROOVE_SAMPLE_OFFSET + offset, copy, bytes);
    if (r) {
        state = 4;
        return r;
    }
    checksum = crc32(checksum, offset, data, bytes);
    position += bytes;
    changed_at = fm1_millis();
    return 0;
}
int groove_samples_finish(void)
{
    if (state != 3 || position != total || header.v1.bytes != total || !valid() ||
        ~checksum != header.v1.crc)
        return GROOVE_PROJECT_INVALID;
    /* Validate codec headers before committing, including data just written
     * through the raw Flash API and not yet visible in the mapped cache. */
    int r = fm1_flash_invalidate(GROOVE_SAMPLE_OFFSET, total);
    if (!r && !mapped_data())
        r = GROOVE_PROJECT_INVALID;
    uint32_t commit = 0;
    if (!r)
        r = fm1_flash_write(GROOVE_SAMPLE_OFFSET + 16, &commit, sizeof commit);
    if (!r)
        r = bind();
    if (r)
        state = 4;
    else groove_fm_library_init();
    return r;
}
void groove_samples_cancel(void)
{
    if (state == 3)
        state = 4;
}
int groove_samples_read(unsigned offset, uint8_t *data, unsigned bytes)
{
    if (state != 2 || !data || !bytes || bytes > 64 || offset > total || bytes > total - offset)
        return GROOVE_PROJECT_INVALID;
    return fm1_flash_read(GROOVE_SAMPLE_OFFSET + offset, data, bytes);
}

int groove_samples_entry_info(unsigned slot, unsigned *frames, char name_out[16])
{
    if (state != 2 || slot >= SAMPLE_DRUM_PADS) return -1;
    const struct sample_entry *s = slot_entry(slot);
    if (frames) *frames = s->frames;
    if (name_out) memcpy(name_out, s->name, 16);
    return s->frames ? 0 : -1;
}

int groove_samples_bind_slices(unsigned slot, unsigned start_pct, unsigned end_pct, unsigned count)
{
    if (state != 2 || slot >= SAMPLE_DRUM_PADS || (count != 2 && count != 4 && count != 8))
        return -1;
    const struct sample_entry *s = slot_entry(slot);
    unsigned total_chunks = s->bytes / SAMPLE_DRUM_CHUNK_BYTES;
    if (!s->frames || total_chunks < count) return -1;
    const uint8_t *mapped = mapped_data();
    if (!mapped) return -1;

    if (end_pct > 100U) end_pct = 100U;
    if (start_pct >= end_pct) start_pct = 0U;
    unsigned c_start = (total_chunks * start_pct) / 100U;
    unsigned c_end   = (total_chunks * end_pct) / 100U;
    if (c_end - c_start < count) c_end = c_start + count;
    if (c_end > total_chunks) {
        c_end = total_chunks;
        c_start = c_end > count ? c_end - count : 0U;
    }
    unsigned span = c_end - c_start;

    fm1_engine_pause();
    for (unsigned p = 0; p < SAMPLE_DRUM_PADS; ++p) {
        if (p < count) {
            unsigned c0 = c_start + (p * span) / count;
            unsigned c1 = c_start + ((p + 1U) * span) / count;
            if (c1 <= c0) c1 = c0 + 1U;
            unsigned c_bytes = (c1 - c0) * SAMPLE_DRUM_CHUNK_BYTES;
            unsigned start_frame = c0 * SAMPLE_DRUM_CHUNK_FRAMES;
            unsigned avail_frames = start_frame < s->frames ? s->frames - start_frame : 0U;
            unsigned c_frames = (c1 - c0) * SAMPLE_DRUM_CHUNK_FRAMES;
            if (c_frames > avail_frames) c_frames = avail_frames;
            char sname[16];
            memset(sname, 0, sizeof sname);
            memcpy(sname, "SLC ", 4);
            sname[4] = (char)('1' + p);
            sname[5] = ' ';
            memcpy(sname + 6, s->name, 8);
            (void)sampledrum_bind(p, mapped + s->offset + c0 * SAMPLE_DRUM_CHUNK_BYTES,
                                  c_bytes, c_frames, sname);
        } else {
            const struct sample_entry *orig = slot_entry(p);
            (void)sampledrum_bind(p, orig->frames ? mapped + orig->offset : NULL,
                                  orig->bytes, orig->frames, orig->name);
        }
    }
    fm1_engine_resume();
    return 0;
}

int groove_samples_restore_bank(void)
{
    if (state != 2) return -1;
    return bind();
}

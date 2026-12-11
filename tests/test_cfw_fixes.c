/* Host-side regression tests for non-storage CFW fixes:
 *  1. app/presets.c: groove_factory_apply_demo(4) (CFW_DEMO_FOX)
 *  2. app/samples.c: groove_samples_bind_slices() trailing frame clamp
 *  3. app/cfw_seq.c: demo_lz77_unpack() dist == 0 guard & demo_raw_len clamp
 */
#include "instrument.h"
#include "cfw_seq.h"
#include "fm_patch.h"
#include "fm1_device.h"
#include "fm1_engine_control.h"
#include "drum808.h"
#include "sampledrum.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Include cfw_seq.c directly so we can unit-test static demo_lz77_unpack()
 * as well as public cfw_demo_name() / cfw_demo_start(). */
#include "../app/cfw_seq.c"

/* ---- Minimal mocks for presets.c, samples.c, cfw_seq.c ---- */
static uint8_t flash_buf[GROOVE_FLASH_BYTES];
static struct groove_project scratch_proj;
static struct groove_project applied_proj;
static struct {
    unsigned pad;
    const uint8_t *data;
    unsigned bytes;
    unsigned frames;
    char name[16];
} bound_pads[8];
static unsigned bound_count = 0;

static uint32_t sim_ms = 1000;
uint32_t fm1_flash_size(void) { return sizeof flash_buf; }
uint32_t fm1_millis(void) { return sim_ms; }
int fm1_flash_read(uint32_t offset, void *dst, size_t bytes)
{
    if (offset + bytes > sizeof flash_buf) return FM1_FLASH_INVALID;
    memcpy(dst, flash_buf + offset, bytes);
    return 0;
}
int fm1_flash_write(uint32_t offset, const void *src, size_t bytes)
{
    if (offset + bytes > sizeof flash_buf) return FM1_FLASH_INVALID;
    memcpy(flash_buf + offset, src, bytes);
    return 0;
}
int fm1_flash_erase(uint32_t offset)
{
    if (offset + FM1_FLASH_SECTOR_BYTES > sizeof flash_buf) return FM1_FLASH_INVALID;
    memset(flash_buf + offset, 0xff, FM1_FLASH_SECTOR_BYTES);
    return 0;
}
const uint8_t *fm1_flash_map(uint32_t offset, size_t bytes)
{
    if (offset + bytes > sizeof flash_buf) return NULL;
    return flash_buf + offset;
}
void fm1_engine_pause(void) {}
void fm1_engine_resume(void) {}
int groove_storage_prepare(void) { return 0; }
void groove_samples_stop(void) {}
void groove_fm_library_init(void) {}
void groove_fm_factory(uint8_t p[156], unsigned program) { memset(p, (int)(program & 0x3f), 156); }
void groove_fm_pack(uint8_t b[128], const uint8_t p[156]) { (void)p; memset(b, 0, 128); }
struct groove_project *groove_project_scratch(void) { return &scratch_proj; }
int groove_project_valid(const struct groove_project *p)
{
    return p && p->tempo >= 30 && p->tempo <= 300 && p->sequence.version == 4;
}
int groove_project_apply(const struct groove_project *p)
{
    applied_proj = *p;
    return 0;
}
void groove_sequence_defaults(struct groove_sequence_options *o)
{
    memset(o, 0, sizeof *o);
    o->version = 4;
    for (unsigned i = 0; i < GROOVE_LOCKS; ++i) o->lock[i].track = 255;
}
void groove_project_arp_defaults(struct groove_project *p) { memset(p->arp, 0, sizeof p->arp); }
static uint32_t cfw_k250_bound_mask = 0;
static uint8_t cfw_k250_zone_seen[32];
void cfw_k250_unbind_all(void) { cfw_k250_bound_mask = 0; memset(cfw_k250_zone_seen, 0, sizeof cfw_k250_zone_seen); }
void cfw_k250_bind_slot(unsigned slot, const uint8_t *data, uint32_t bytes,
                        uint32_t frames, const char *name,
                        uint8_t root_meta, uint8_t loop_meta, uint8_t zone_hi)
{
    (void)data; (void)bytes; (void)frames; (void)name; (void)root_meta; (void)loop_meta;
    if (slot < 32U) {
        cfw_k250_bound_mask |= (1U << slot);
        cfw_k250_zone_seen[slot] = zone_hi;
    }
}
void cfw_k250_bind_commit(void) {}
int sampledrum_bind(unsigned pad, const uint8_t *data, unsigned bytes, unsigned frames, const char *name)
{
    if (pad < 8) {
        bound_pads[pad].pad = pad;
        bound_pads[pad].data = data;
        bound_pads[pad].bytes = bytes;
        bound_pads[pad].frames = frames;
        memset(bound_pads[pad].name, 0, sizeof bound_pads[pad].name);
        if (name) memcpy(bound_pads[pad].name, name, 15);
        ++bound_count;
    }
    return 0;
}
void groove_sequence_read(unsigned track, unsigned first, struct groove_step *cells, unsigned count)
{ (void)track; (void)first; memset(cells, 0, count * sizeof *cells); }
void groove_sequence_replace(unsigned track, unsigned first, const struct groove_step *cells, unsigned count)
{ (void)track; (void)first; (void)cells; (void)count; }
void groove_sequence_length_set(unsigned track, unsigned steps) { (void)track; (void)steps; }
unsigned groove_sequence_length(unsigned track) { (void)track; return 64; }
void groove_get_view(unsigned track, unsigned step, struct groove_view *v)
{ (void)track; (void)step; memset(v, 0, sizeof *v); v->tempo = 120; }
static unsigned midi_on_count = 0, midi_off_count = 0;
static unsigned midi_ch_mask = 0;
static unsigned midi_snare_seen = 0;
int groove_midi_local(const uint8_t *msg, size_t bytes)
{
    if (bytes == 3) {
        uint8_t st = msg[0] & 0xF0U;
        uint8_t ch = msg[0] & 0x0FU;
        if (st == 0x90U && msg[2] > 0) {
            ++midi_on_count;
            midi_ch_mask |= (1U << ch);
            if (ch == 0 && msg[1] == 38) ++midi_snare_seen;
        } else if (st == 0x80U || (st == 0x90U && msg[2] == 0)) {
            ++midi_off_count;
        }
    }
    return 0;
}
void groove_midi_panic(void) {}
void cfw_dsp_note_on(uint8_t track, uint8_t note, uint8_t vel) { (void)track; (void)note; (void)vel; }
void cfw_dsp_note_off(uint8_t track, uint8_t note) { (void)track; (void)note; }
void cfw_dsp_all_notes_off(uint8_t track) { (void)track; }
void cfw_dsp_set_track_engine(unsigned track, unsigned engine) { (void)track; (void)engine; }
unsigned cfw_dsp_get_track_engine(unsigned track) { (void)track; return 0; }
void cfw_dsp_set_sampler_loop(unsigned pad, unsigned mode) { (void)pad; (void)mode; }
void cfw_dsp_set_param(unsigned track, unsigned param, int32_t value) { (void)track; (void)param; (void)value; }
unsigned cfw_dsp_param_get(unsigned track, unsigned idx) { (void)track; (void)idx; return 0; }
unsigned groove_step_setting(unsigned track, unsigned step, unsigned setting) { (void)track; (void)step; (void)setting; return 0; }
int groove_step_setting_edit(unsigned track, unsigned step, unsigned setting, int delta) { (void)track; (void)step; (void)setting; (void)delta; return 0; }
unsigned groove_pad_count(unsigned track) { (void)track; return 0; }
int groove_sequence_chord(unsigned track, unsigned step, const uint8_t *notes, unsigned count, unsigned velocity) { (void)track; (void)step; (void)notes; (void)count; (void)velocity; return 0; }
void groove_mix_toggle(unsigned track, int solo) { (void)track; (void)solo; }
unsigned groove_midi_input_channel(unsigned track) { return track == 7 ? 9U : track; }
void groove_edit_record(unsigned enabled, unsigned track, unsigned step) { (void)enabled; (void)track; (void)step; }
void fm1_engine_stop(void) {}
int fm1_flash_invalidate(uint32_t offset, size_t bytes) { (void)offset; (void)bytes; return 0; }
unsigned cfw_dsp_engine_get(unsigned track) { (void)track; return CFW_ENG_STOCK; }
void cfw_dsp_engine_set(unsigned track, unsigned eng) { (void)track; (void)eng; }
void cfw_dsp_set_tempo_bpm(unsigned bpm) { (void)bpm; }
void cfw_dsp_fx_get(struct cfw_fx_state *out) { if (out) memset(out, 0, sizeof *out); }
static const fm1_param_t dummy_param = { .name = "P", .max = 127, .def = 64 };
const fm1_param_t *drum808_param(int part, int parameter) { (void)part; (void)parameter; return &dummy_param; }
int drum808_nparams(int part) { (void)part; return 0; }
const fm1_param_t *sampledrum_param(unsigned parameter) { (void)parameter; return &dummy_param; }

uint32_t groove_crc32(uint32_t crc, const void *data, unsigned bytes)
{
    static const uint32_t table[16] = {
        0x00000000U, 0x1db71064U, 0x3b6e20c8U, 0x26d930acU,
        0x76dc4190U, 0x6b6b51f4U, 0x4db26158U, 0x5005713cU,
        0xedb88320U, 0xf00f9344U, 0xd6d6a3e8U, 0xcb61b38cU,
        0x9b64c2b0U, 0x86d3d2d4U, 0xa00ae278U, 0xbdbdf21cU
    };
    const uint8_t *p = data;
    while (bytes--) {
        crc ^= *p++;
        crc = (crc >> 4) ^ table[crc & 15U];
        crc = (crc >> 4) ^ table[crc & 15U];
    }
    return crc;
}

static int failures = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __func__, __LINE__, msg); \
        ++failures; \
        return; \
    } \
} while (0)

/* ---- Test 1: groove_factory_apply_demo for all 5 demos ---- */
static void test_factory_demo_fox(void)
{
    for (unsigned d = 0; d < CFW_DEMO_COUNT; ++d) {
        memset(&applied_proj, 0, sizeof applied_proj);
        int r = groove_factory_apply_demo(d);
        CHECK(r == 0, "groove_factory_apply_demo must succeed for all 0..CFW_DEMO_COUNT-1 (including Fox demo 4)");
        CHECK(applied_proj.tempo >= 60 && applied_proj.tempo <= 200, "demo project must have valid tempo");
    }
    CHECK(groove_factory_apply_demo(CFW_DEMO_COUNT) == GROOVE_PROJECT_INVALID,
          "out-of-range demo_id must return GROOVE_PROJECT_INVALID");
}

/* ---- Test 2: demo_lz77_unpack with dist == 0 ---- */
static void test_demo_lz77_dist_zero(void)
{
    /* Token: 0x80 (back-reference, len = 3), dist = 0x00 (invalid dist == 0) */
    const uint8_t src[] = { 0x80, 0x00 };
    uint8_t dst[8];
    memset(dst, 0xAA, sizeof dst); /* Poison buffer to catch self-read of uninitialized dst[out] */
    demo_lz77_unpack(src, sizeof src, dst, sizeof dst);
    CHECK(dst[0] == 0 && dst[1] == 0 && dst[2] == 0,
          "demo_lz77_unpack with dist==0 must write 0U instead of reading uninitialized dst[out]");
}

/* ---- Test 3: groove_samples_bind_slices partial trailing chunk ---- */
static void test_samples_bind_slices_clamp(void)
{
    memset(flash_buf, 0xff, sizeof flash_buf);
    memset(bound_pads, 0, sizeof bound_pads);
    bound_count = 0;

    /* Build a valid sample bank header with 1 sample of 500 frames (not a multiple of 320):
     * 2 chunks (640 chunk-capacity) -> slice 0 = chunk 0 (320 frames), slice 1 = chunk 1 (should be 180 frames, NOT 320!). */
    struct {
        uint32_t magic, version, bytes, crc, commit, rate, reserved[2];
        struct { uint32_t offset, frames, bytes; char name[16]; } entry[16];
        uint8_t padding[32];
    } hdr;
    memset(&hdr, 0, sizeof hdr);
    hdr.magic = 0x53314d46U; /* 'FM1S' */
    hdr.version = 1;
    hdr.rate = 32000;
    hdr.entry[0].offset = 512;
    hdr.entry[0].frames = 500;
    hdr.entry[0].bytes = 2U * SAMPLE_DRUM_CHUNK_BYTES; /* 2 chunks of 228 bytes */
    memcpy(hdr.entry[0].name, "TEST500", 7);
    for (unsigned i = 1; i < 16; ++i)
        hdr.entry[i].offset = 512 + hdr.entry[0].bytes;
    hdr.bytes = 512 + hdr.entry[0].bytes;
    hdr.crc = 0;
    hdr.commit = 0;

    memcpy(flash_buf + GROOVE_SAMPLE_OFFSET, &hdr, sizeof hdr);
    memset(flash_buf + GROOVE_SAMPLE_OFFSET + 512, 0, hdr.entry[0].bytes);
    for (unsigned c = 0; c < 2; ++c) {
        uint8_t *ch = flash_buf + GROOVE_SAMPLE_OFFSET + 512 + c * SAMPLE_DRUM_CHUNK_BYTES;
        ch[0] = 1; ch[1] = 0x45; ch[2] = 20; ch[3] = 0x5a;
    }
    uint32_t crc = groove_crc32(~0U, flash_buf + GROOVE_SAMPLE_OFFSET, hdr.bytes);
    hdr.crc = ~crc;
    memcpy(flash_buf + GROOVE_SAMPLE_OFFSET, &hdr, sizeof hdr);

    groove_samples_init();
    while (groove_samples_status() == 1)
        groove_samples_poll();
    CHECK(groove_samples_status() == 2, "sample bank must validate as ready");

    bound_count = 0;
    int r = groove_samples_bind_slices(0, 0, 100, 2);
    CHECK(r == 0, "groove_samples_bind_slices must succeed");
    CHECK(bound_pads[0].frames == 320, "slice 0 should have 320 frames");
    CHECK(bound_pads[1].frames == 180, "slice 1 must clamp to remaining 180 frames (not 320)");
}

/* ---- Test 4: End-to-End Exact MIDI Playback of All 6 Demos ---- */
static void test_all_6_demos_exact_midi_playback(void)
{
    CHECK(CFW_DEMO_COUNT == 6U, "CFW_DEMO_COUNT must equal 6 curated demos");
    for (unsigned d = 0; d < CFW_DEMO_COUNT; ++d) {
        midi_on_count = 0;
        midi_off_count = 0;
        midi_ch_mask = 0;
        midi_snare_seen = 0;
        sim_ms = 1000;
        CHECK(cfw_demo_start(d) == 0, "cfw_demo_start must succeed for all 6 demos");

        uint32_t max_ms = ((uint32_t)cfw_demo_duration_sec(d) + 8U) * 1000U;
        for (uint32_t step = 0; step <= max_ms && cfw_demo_playing(); step += 5U) {
            sim_ms = 1000U + step;
            cfw_seq_control_poll();
        }
        CHECK(!cfw_demo_playing(), "demo must finish cleanly within duration window");
        CHECK(midi_on_count > 100, "demo must emit expected MIDI note-on events");
        CHECK(midi_on_count == midi_off_count, "every Note-On must have a matching Note-Off (0 stuck notes)");

        /* Track 7 maps to MIDI ch 9; tracks 0..6 map to MIDI ch 0..6 */
        unsigned expected_all8 = 0x007FU | (1U << 9);
        if (d == 3U) {
            /* Song 4 (K250 Suite) uses 6 tracks: T0, T1, T2, T3, T4, T6 */
            unsigned expected_suite = 0x005FU;
            CHECK((midi_ch_mask & expected_suite) == expected_suite,
                  "Song 4 (K250 Suite) must trigger its 6 score tracks cleanly");
        } else {
            CHECK((midi_ch_mask & expected_all8) == expected_all8,
                  "Songs 1..3, 5, 6 must trigger all 8 tracks (0..7)");
        }
        if (d == 2U || d == 4U || d == 5U) {
            CHECK(midi_snare_seen > 10, "March, Hip-Hop & Metal Trap must emit snare drum (MIDI 38) on Track 0");
        }
    }
}

/* ---- Test 5: v2 32-Slot K250 Bank + Keygroup Zone Metadata ---- */
static void test_v2_32slot_and_keygroup_bank(void)
{
    memset(flash_buf, 0xff, sizeof flash_buf);
    struct {
        uint32_t magic, version, bytes, crc, commit, rate, reserved[2];
        struct { uint32_t offset, frames, bytes; char name[16]; } entry[32];
        uint8_t root_meta[32], loop_meta[32], zone_hi[32];
    } hdr;
    memset(&hdr, 0, sizeof hdr);
    hdr.magic = 0x53314d46U;
    hdr.version = 2U;
    hdr.rate = 32000U;
    hdr.reserved[0] = 0x3035324BU; /* 'K250' */
    uint32_t cur = 1024U;
    for (unsigned i = 0; i < 32U; ++i) {
        hdr.entry[i].offset = cur;
        hdr.entry[i].frames = 320U;
        hdr.entry[i].bytes = SAMPLE_DRUM_CHUNK_BYTES;
        snprintf(hdr.entry[i].name, sizeof hdr.entry[i].name, "S%02u", i + 1U);
        hdr.root_meta[i] = (uint8_t)(0x80U | 60U);
        hdr.loop_meta[i] = 64U;
        if (i == 0) hdr.zone_hi[i] = 52U;
        else if (i == 1) hdr.zone_hi[i] = 74U;
        else if (i == 2) hdr.zone_hi[i] = 127U;
        uint8_t *ch = flash_buf + GROOVE_SAMPLE_OFFSET + cur;
        memset(ch, 0, SAMPLE_DRUM_CHUNK_BYTES);
        ch[0] = 1; ch[1] = 0x45; ch[2] = 20; ch[3] = 0x5a;
        cur += SAMPLE_DRUM_CHUNK_BYTES;
    }
    hdr.bytes = cur;
    memcpy(flash_buf + GROOVE_SAMPLE_OFFSET, &hdr, sizeof hdr);
    hdr.crc = ~groove_crc32(~0U, flash_buf + GROOVE_SAMPLE_OFFSET, hdr.bytes);
    memcpy(flash_buf + GROOVE_SAMPLE_OFFSET, &hdr, sizeof hdr);

    groove_samples_init();
    while (groove_samples_status() == 1)
        groove_samples_poll();
    CHECK(groove_samples_status() == 2, "v2 32-slot K250 bank must validate cleanly");
    CHECK(cfw_k250_bound_mask == 0xFFFFFFFFU, "all 32 K250 slots must bind");
    CHECK(cfw_k250_zone_seen[0] == 52U && cfw_k250_zone_seen[1] == 74U && cfw_k250_zone_seen[2] == 127U,
          "keygroup upper split notes must propagate cleanly from v2 header");
}

int main(void)
{
    test_factory_demo_fox();
    test_demo_lz77_dist_zero();
    test_samples_bind_slices_clamp();
    test_all_6_demos_exact_midi_playback();
    test_v2_32slot_and_keygroup_bank();

    if (failures) {
        fprintf(stderr, "TOTAL FAILURES: %d\n", failures);
        return 1;
    }
    printf("ALL CFW FIX TESTS PASSED\n");
    return 0;
}

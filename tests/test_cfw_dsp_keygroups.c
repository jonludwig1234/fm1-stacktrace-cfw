#define FM1_HOST_TEST
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "instrument.h"
#include "cfw_dsp.h"

/* Stubs needed by cfw_dsp.c */
int fm1_sea_decode_groups(const uint8_t *src, size_t bytes, unsigned shift,
                          const int16_t *table, unsigned first, unsigned last,
                          int32_t state[8], int16_t out[20]) {
    (void)src; (void)bytes; (void)shift; (void)table; (void)first; (void)last; (void)state;
    memset(out, 0, sizeof(int16_t) * 20);
    return 0;
}
unsigned groove_midi_input_channel(unsigned track) { return track == 7 ? 9U : track; }
unsigned groove_engine_voice_limit(void) { return 24U; }
void cfw_dsp_host_dummy(void) {}
#include "../app/cfw_dsp.c"

int main(void) {
    cfw_dsp_init();
    uint8_t dummy_chunk[228] = {1, 0x45, 20, 0x5a};
    cfw_k250_unbind_all();
    /* Slots 0..2: 3-zone Grand Piano keygroup (C2..E3, F3..D5, D#5..G9) */
    cfw_k250_bind_slot(0, dummy_chunk, 228, 320, "GRAND PNO LO", 0x80 | 36, 32, 52);
    cfw_k250_bind_slot(1, dummy_chunk, 228, 320, "GRAND PNO MD", 0x80 | 60, 32, 74);
    cfw_k250_bind_slot(2, dummy_chunk, 228, 320, "GRAND PNO HI", 0x80 | 84, 32, 127);
    /* Slot 3: Standalone Rhodes (zone_hi = 0) */
    cfw_k250_bind_slot(3, dummy_chunk, 228, 320, "RHODES EP", 0x80 | 60, 32, 0);
    /* Slot 25 (in upper 16..31 half!): Custom User Vox (zone_hi = 0) */
    cfw_k250_bind_slot(25, dummy_chunk, 228, 320, "USER VOX 26", 0x80 | 60, 32, 0);
    cfw_k250_bind_commit();

    assert(cfw_k250_loaded_count() == 5U);
    assert(strcmp(cfw_k250_slot_name(32), "DRUM KIT (36+)") == 0);
    assert(strcmp(cfw_k250_slot_name(25), "USER VOX 26") == 0);

    /* Track 1 assigned Slot 0 (Keygroup head): test Low, Mid, High note splits */
    cfw_dsp_param_set(1, 0, 0);
    cfw_dsp_note_on(1, 36, 100); assert(k250_v[0].slot == 0);
    cfw_dsp_note_on(1, 60, 100); assert(k250_v[1].slot == 1);
    cfw_dsp_note_on(1, 84, 100); assert(k250_v[2].slot == 2);

    /* Track 2 assigned Slot 1 (Keygroup middle): resolves head=0 -> picks Low for C2! */
    cfw_dsp_param_set(2, 0, 1);
    cfw_dsp_note_on(2, 40, 100); assert(k250_v[3].slot == 0);

    /* Track 3 assigned Slot 3 (Standalone): always stays Slot 3 */
    cfw_dsp_param_set(3, 0, 3);
    cfw_dsp_note_on(3, 36, 100); assert(k250_v[4].slot == 3);
    cfw_dsp_note_on(3, 84, 100); assert(k250_v[5].slot == 3);

    /* Track 4 assigned Slot 25 (>16!): triggers slot 25 cleanly */
    cfw_dsp_param_set(4, 0, 25);
    cfw_dsp_note_on(4, 60, 100); assert(k250_v[6].slot == 25);

    /* Track 0 Drum Kit (slot=32): MIDI 61 (36+25) maps to slot 25 */
    cfw_dsp_param_set(0, 0, 32);
    cfw_dsp_note_on(0, 61, 100); assert(k250_v[7].slot == 25);

    printf("ALL CFW DSP 32-SLOT & KEYGROUP RUNTIME TESTS PASSED\n");
    return 0;
}

/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "cfw_dsp.h"
#include "fm1_sea.h"
#include <string.h>

#ifdef FM1_HOST_TEST
#include <stdatomic.h>
#define CFW_WORD _Atomic(unsigned)
#else
#define CFW_WORD volatile unsigned
#endif

/* ============================================================================
 * Fixed-point LUTs in internal SRAM (.volatile_ram.fm1) - Flash-write safe!
 * ============================================================================ */
/* SEA5 quantizer table (MIT, Copyright (c) 2025 Dani Biro). */
static FM1_AUDIO_DATA const int16_t k250_dqt[512] = {
    1,-1,3,-3,5,-5,7,-7,9,-9,11,-11,13,-13,15,-15,
    17,-17,19,-19,21,-21,23,-23,25,-25,27,-27,29,-29,31,-31,
    4,-4,13,-13,23,-23,33,-33,43,-43,53,-53,63,-63,73,-73,
    83,-83,93,-93,103,-103,113,-113,123,-123,133,-133,143,-143,155,-155,
    11,-11,35,-35,63,-63,91,-91,119,-119,147,-147,175,-175,203,-203,
    231,-231,259,-259,287,-287,315,-315,343,-343,371,-371,399,-399,434,-434,
    21,-21,70,-70,126,-126,182,-182,238,-238,294,-294,350,-350,406,-406,
    462,-462,518,-518,574,-574,630,-630,686,-686,742,-742,798,-798,868,-868,
    36,-36,120,-120,216,-216,312,-312,408,-408,504,-504,600,-600,696,-696,
    792,-792,888,-888,984,-984,1080,-1080,1176,-1176,1272,-1272,1368,-1368,1488,-1488,
    56,-56,188,-188,338,-338,488,-488,638,-638,788,-788,938,-938,1088,-1088,
    1238,-1238,1388,-1388,1538,-1538,1688,-1688,1838,-1838,1988,-1988,2138,-2138,2325,-2325,
    81,-81,270,-270,486,-486,702,-702,918,-918,1134,-1134,1350,-1350,1566,-1566,
    1782,-1782,1998,-1998,2214,-2214,2430,-2430,2646,-2646,2862,-2862,3078,-3078,3348,-3348,
    113,-113,375,-375,675,-675,975,-975,1275,-1275,1575,-1575,1875,-1875,2175,-2175,
    2475,-2475,2775,-2775,3075,-3075,3375,-3375,3675,-3675,3975,-3975,4275,-4275,4650,-4650,
    149,-149,498,-498,896,-896,1294,-1294,1692,-1692,2090,-2090,2488,-2488,2886,-2886,
    3284,-3284,3682,-3682,4080,-4080,4478,-4478,4876,-4876,5274,-5274,5672,-5672,6169,-6169,
    193,-193,643,-643,1157,-1157,1671,-1671,2185,-2185,2699,-2699,3213,-3213,3727,-3727,
    4241,-4241,4755,-4755,5269,-5269,5783,-5783,6297,-6297,6811,-6811,7325,-7325,7967,-7967,
    242,-242,808,-808,1454,-1454,2100,-2100,2746,-2746,3392,-3392,4038,-4038,4684,-4684,
    5330,-5330,5976,-5976,6622,-6622,7268,-7268,7914,-7914,8560,-8560,9206,-9206,10013,-10013,
    299,-299,995,-995,1791,-1791,2587,-2587,3383,-3383,4179,-4179,4975,-4975,5771,-5771,
    6567,-6567,7363,-7363,8159,-8159,8955,-8955,9751,-9751,10547,-10547,11343,-11343,12338,-12338,
    362,-362,1208,-1208,2174,-2174,3140,-3140,4106,-4106,5072,-5072,6038,-6038,7004,-7004,
    7970,-7970,8936,-8936,9902,-9902,10868,-10868,11834,-11834,12800,-12800,13766,-13766,14973,-14973,
    434,-434,1445,-1445,2601,-2601,3757,-3757,4913,-4913,6069,-6069,7225,-7225,8381,-8381,
    9537,-9537,10693,-10693,11849,-11849,13005,-13005,14161,-14161,15317,-15317,16473,-16473,17918,-17918,
    512,-512,1705,-1705,3069,-3069,4433,-4433,5797,-5797,7161,-7161,8525,-8525,9889,-9889,
    11253,-11253,12617,-12617,13981,-13981,15345,-15345,16709,-16709,18073,-18073,19437,-19437,21142,-21142,
    598,-598,1993,-1993,3587,-3587,5181,-5181,6775,-6775,8369,-8369,9963,-9963,11557,-11557,
    13151,-13151,14745,-14745,16339,-16339,17933,-17933,19527,-19527,21121,-21121,22715,-22715,24707,-24707,
};

/* Base Q16 increments for 32000 Hz source @ 44100 Hz output across 12 semitones. */
static FM1_AUDIO_DATA const uint32_t k250_oct0_inc[12] = {
    47554U, 50382U, 53378U, 56552U, 59915U, 63478U,
    67252U, 71251U, 75488U, 79977U, 84732U, 89771U
};

/* Quarter-wave sine Q15 (0..pi/2, 65 entries: idx 0..64) for Phaser LFO. */
static FM1_AUDIO_DATA const int16_t qsin_lut[65] = {
        0,   804,  1608,  2410,  3212,  4011,  4808,  5602,
     6393,  7179,  7962,  8739,  9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
    27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
    32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
    32767
};

enum {
    K250_VOICES = 8,
    K250_CHUNK_BYTES = 228,
    K250_CHUNK_FRAMES = 320,
    RING_FRAMES = 2048,     /* 22050 Hz stereo ring => ~92.8 ms (8192 B) */
    RING_MASK = RING_FRAMES - 1,
    MIDI_RING = 64
};

/* Per-track engine & parameter config (8 tracks) */
static uint8_t track_engine[8];
static uint8_t track_params[8][4];
static uint8_t active_ui_track;
static struct cfw_fx_state fx_cfg;

/* USB Live telemetry */
static volatile uint32_t usb_rx_last_block, usb_tx_last_block, block_counter;

/* Control -> Audio lock-free MIDI queue */
static struct {
    CFW_WORD read, write;
    uint32_t msg[MIDI_RING];
} midi_q __attribute__((aligned(32)));

/* Global DSP state */
static uint32_t dsp_tempo_bpm = 120U;

/* User-curated K250 SEA5 flash slots (up to 16 instruments in 456 KiB bank) */
struct k250_slot_info {
    const uint8_t *data;
    uint32_t bytes;
    uint32_t frames;
    uint32_t loop_start;
    uint8_t root_midi;
    uint8_t half_rate;
    uint8_t is_drum;
    uint8_t zone_hi;
    char name[16];
};
static struct k250_slot_info k250_slots[CFW_K250_SLOTS];
static CFW_WORD k250_bank_ready;

/* Polyphonic K250 voices */
struct k250_voice {
    uint8_t active, held, stage, track, slot, note, vel;
    uint32_t pos;
    uint32_t frac_q16;
    uint32_t step_q16;
    uint32_t end;
    uint32_t loop_start;
    uint32_t next_group;
    uint32_t age;
    int32_t env_q20; /* 0..1048544 (= 32767 << 5) */
    int32_t lp_z;
    int32_t dec_state[8];
    int16_t pcm[2 * FM1_SEA_GROUP];
};
static struct k250_voice k250_v[K250_VOICES];
static uint32_t k250_age;

/* Punch FX stereo ring capture buffer at 22050 Hz (8 KiB) */
static int16_t ring_buf[RING_FRAMES * 2];
static uint32_t ring_write_idx;
static uint32_t ring_downsample_tog;
static uint32_t punch_read_q16;
static uint32_t punch_speed_q16 = 65536U;
static uint8_t punch_latched_mode;
static int32_t wash_hpf_l, wash_hpf_r, wash_lp_l, wash_lp_r;

/* Grit FX state */
static int32_t crush_hold_l, crush_hold_r;
static uint32_t crush_cnt;
static int32_t ap_l[4], ap_r[4], ap_fb_l, ap_fb_r;
static uint32_t phaser_phase;
static int32_t sc_env_q15;

/* MIDI Learn bindings */
static uint8_t learn_armed;
static int16_t learn_cc[CFW_LEARN_TARGETS];

/* ============================================================================
 * Audio Helpers (all FM1_AUDIO_CODE, zero libc)
 * ============================================================================ */
static FM1_AUDIO_CODE int32_t clip24(int64_t x)
{
    if (x > 8388607) return 8388607;
    if (x < -8388608) return -8388608;
    return (int32_t)x;
}

static FM1_AUDIO_CODE int32_t fast_sin_q15(uint32_t ph)
{
    uint32_t p = ph >> 24;
    uint32_t q = p >> 6;
    uint32_t idx = p & 63U;
    int32_t v;
    if (q == 0) v = qsin_lut[idx];
    else if (q == 1) v = qsin_lut[64U - idx];
    else if (q == 2) v = -qsin_lut[idx];
    else v = -qsin_lut[64U - idx];
    return v;
}

static FM1_AUDIO_CODE void audio_barrier(void)
{
#ifndef FM1_HOST_TEST
    __asm__ volatile("csync" ::: "memory");
#endif
}

static FM1_AUDIO_CODE uint32_t k250_calc_step(const struct k250_slot_info *s, uint8_t track, uint8_t note)
{
    int tune = ((int)track_params[track][3] - 50) / 2;
    int diff = s->is_drum ? tune : ((int)note - (int)s->root_midi + tune);
    if (s->half_rate) diff -= 12;
    int oct = diff >= 0 ? (diff / 12) : -(((-diff) + 11) / 12);
    unsigned semi = (unsigned)(diff - oct * 12);
    uint32_t base = k250_oct0_inc[semi];
    if (oct > 3) oct = 3;
    if (oct < -5) oct = -5;
    return oct >= 0 ? (base << (unsigned)oct) : (base >> (unsigned)(-oct));
}

static FM1_AUDIO_CODE void k250_note_on(uint8_t track, uint8_t note, uint8_t vel)
{
    if (!k250_bank_ready) return;
    unsigned slot_param = track_params[track][0];
    unsigned slot;
    if (slot_param >= CFW_K250_SLOTS) {
        slot = (note >= 36U ? (note - 36U) : note) & (CFW_K250_SLOTS - 1U);
    } else {
        slot = slot_param;
        if (k250_slots[slot].zone_hi > 0U && !k250_slots[slot].is_drum) {
            unsigned head = slot;
            while (head > 0U && k250_slots[head - 1U].zone_hi > 0U &&
                   k250_slots[head - 1U].zone_hi < 127U &&
                   !k250_slots[head - 1U].is_drum) {
                --head;
            }
            unsigned z = head;
            while (z + 1U < CFW_K250_SLOTS &&
                   k250_slots[z].zone_hi > 0U && k250_slots[z].zone_hi < 127U &&
                   note > k250_slots[z].zone_hi &&
                   k250_slots[z + 1U].data && k250_slots[z + 1U].zone_hi > 0U) {
                ++z;
            }
            slot = z;
        }
    }
    const struct k250_slot_info *s = &k250_slots[slot];
    if (!s->data || !s->frames) return;

    unsigned pick = 0;
    uint32_t best_age = 0xFFFFFFFFU;
    for (unsigned i = 0; i < K250_VOICES; ++i) {
        if (!k250_v[i].active) { pick = i; break; }
        uint32_t score = (k250_v[i].stage == 3U ? 0U : 0x80000000U) | k250_v[i].age;
        if (score < best_age) { best_age = score; pick = i; }
    }

    struct k250_voice *v = &k250_v[pick];
    v->active = 1;
    v->held = 1;
    v->stage = 1;
    v->track = track;
    v->slot = (uint8_t)slot;
    v->note = note;
    v->vel = vel ? vel : 100U;
    v->pos = 0;
    v->frac_q16 = 0;
    v->step_q16 = k250_calc_step(s, track, note);
    v->end = s->frames;
    v->loop_start = s->loop_start;
    v->next_group = 0xFFFFFFFFU;
    v->env_q20 = 0;
    v->lp_z = 0;
    v->age = ++k250_age;
}

static FM1_AUDIO_CODE int k250_sample_at(struct k250_voice *v, uint32_t pos)
{
    const struct k250_slot_info *s = &k250_slots[v->slot];
    if (!s->data || pos >= s->frames) return 0;
    uint32_t group = pos / FM1_SEA_GROUP;
    uint32_t next = v->next_group;
    if (next == 0xFFFFFFFFU || group >= next || next - group > 2U) {
        unsigned chunk = (unsigned)(group / 16U);
        unsigned last = (unsigned)(group % 16U);
        unsigned first = (next != 0xFFFFFFFFU && next <= group && (next / 16U) == chunk)
            ? (unsigned)(next % 16U) : 0U;
        size_t offset = (size_t)chunk * K250_CHUNK_BYTES;
        if (offset > s->bytes || K250_CHUNK_BYTES > s->bytes - offset ||
            fm1_sea_decode_groups(s->data + offset, K250_CHUNK_BYTES, 5U, k250_dqt,
                                  first, last, v->dec_state,
                                  v->pcm + (group & 1U) * FM1_SEA_GROUP) != 0) {
            v->active = 0;
            return 0;
        }
        v->next_group = group + 1U;
    }
    return v->pcm[(group & 1U) * FM1_SEA_GROUP + (pos % FM1_SEA_GROUP)];
}

/* ============================================================================
 * Note & Transport Routing (FM1_AUDIO_CODE)
 * ============================================================================ */
FM1_AUDIO_CODE void cfw_dsp_note_on(uint8_t track, uint8_t note, uint8_t vel)
{
    if (track >= 8U || note > 127U) return;
    if (note == 36U && fx_cfg.sidechain > 0) {
        cfw_dsp_sidechain_trigger((uint8_t)(((unsigned)(vel ? vel : 100U) * fx_cfg.sidechain) / 100U));
    }
    if (!vel) {
        cfw_dsp_note_off(track, note);
        return;
    }
    if (track_engine[track] == CFW_ENG_K250) {
        k250_note_on(track, note, vel);
    }
}

FM1_AUDIO_CODE void cfw_dsp_note_off(uint8_t track, uint8_t note)
{
    if (track >= 8U) return;
    for (unsigned i = 0; i < K250_VOICES; ++i) {
        if (k250_v[i].active && k250_v[i].track == track && k250_v[i].note == note) {
            k250_v[i].held = 0;
            k250_v[i].stage = 3U;
        }
    }
}

FM1_AUDIO_CODE void cfw_dsp_all_notes_off(uint8_t track)
{
    for (unsigned i = 0; i < K250_VOICES; ++i) {
        if (track >= 8U || k250_v[i].track == track) {
            k250_v[i].held = 0;
            k250_v[i].stage = 3U;
        }
    }
}

FM1_AUDIO_CODE void cfw_dsp_sidechain_trigger(uint8_t strength)
{
    int32_t s = ((int32_t)strength * 32767) / 127;
    if (s > 32767) s = 32767;
    if (s > sc_env_q15) sc_env_q15 = s;
}

FM1_AUDIO_CODE void cfw_dsp_set_tempo_bpm(unsigned bpm)
{
    if (bpm >= 30U && bpm <= 300U) dsp_tempo_bpm = bpm;
}

/* ============================================================================
 * Per-Block Audio Renderer (FM1_AUDIO_CODE, 128-frame stereo Q23 additive)
 * ============================================================================ */
static FM1_AUDIO_CODE void drain_midi_queue(void)
{
    unsigned r = midi_q.read;
    while (r != midi_q.write) {
        audio_barrier();
        uint32_t ev = midi_q.msg[r & (MIDI_RING - 1U)];
        audio_barrier();
        r++;
        uint8_t st = (uint8_t)(ev & 0xffU);
        uint8_t d1 = (uint8_t)((ev >> 8) & 0x7fU);
        uint8_t d2 = (uint8_t)((ev >> 16) & 0x7fU);
        uint8_t mask = (uint8_t)((ev >> 24) & 0xffU);
        unsigned type = st & 0xf0U;
        if (st == 0xffU) {
            for (uint8_t t = 0; t < 8U; ++t)
                if (mask & (1U << t)) cfw_dsp_all_notes_off(t);
            continue;
        }
        for (uint8_t t = 0; t < 8U; ++t) {
            if (!(mask & (1U << t))) continue;
            if (type == 0x90U && d2 > 0) cfw_dsp_note_on(t, d1, d2);
            else if (type == 0x80U || (type == 0x90U && d2 == 0)) cfw_dsp_note_off(t, d1);
            else if (type == 0xC0U && track_engine[t] == CFW_ENG_K250) {
                track_params[t][0] = d1 <= CFW_K250_SLOTS ? d1 : (d1 & (CFW_K250_SLOTS - 1U));
            }
        }
    }
    midi_q.read = r;
}

static FM1_AUDIO_CODE void render_k250(int32_t *out)
{
    if (!k250_bank_ready) return;
    for (unsigned i = 0; i < K250_VOICES; ++i) {
        struct k250_voice *v = &k250_v[i];
        if (!v->active) continue;
        unsigned t = v->track & 7U;
        if (track_engine[t] != CFW_ENG_K250) { v->held = 0; v->stage = 3U; }

        const struct k250_slot_info *s = &k250_slots[v->slot];
        if (!s->data || !s->frames) { v->active = 0; continue; }

        /* Parameter 1: LPF cutoff (0..100), Parameter 2: Release speed (0..100) */
        int32_t cut_p = (int32_t)track_params[t][1];
        int32_t cut_q12 = 160 + (cut_p * 39) + ((cut_p * cut_p) >> 4);
        if (cut_q12 > 4096) cut_q12 = 4096;

        int32_t rel_p = (int32_t)track_params[t][2];
        int32_t rel_step = 1100 - (rel_p * 10);
        if (rel_p > 70) rel_step = 400 - ((rel_p - 70) * 12);
        if (rel_step < 10) rel_step = 10;

        int32_t gain_q15 = ((int32_t)v->vel * 16000) / 127;

        for (unsigned n = 0; n < FM1_BLOCK_FRAMES; ++n) {
            if (v->stage == 1U) {
                v->env_q20 += 65536; /* ~0.36ms anti-click attack */
                if (v->env_q20 >= 1048544) { v->env_q20 = 1048544; v->stage = 2U; }
            } else if (v->stage == 3U) {
                v->env_q20 -= rel_step;
                if (v->env_q20 <= 0) {
                    v->env_q20 = 0; v->active = 0; v->stage = 0; break;
                }
            }

            if (v->pos >= v->end) {
                if (v->loop_start < v->end && v->loop_start > 0U) {
                    v->pos = v->loop_start;
                    v->next_group = 0xFFFFFFFFU;
                } else {
                    v->active = 0; v->stage = 0; break;
                }
            }

            int a = k250_sample_at(v, v->pos);
            if (!v->active) break;
            uint32_t pos2 = v->pos + 1U;
            if (pos2 >= v->end) {
                pos2 = (v->loop_start < v->end && v->loop_start > 0U) ? v->loop_start : v->pos;
            }
            int b = k250_sample_at(v, pos2);
            if (!v->active) break;

            int32_t interp = (a << 8) + (int32_t)(((int64_t)(b - a) * (int64_t)v->frac_q16) >> 8);
            if (cut_q12 < 4096) {
                v->lp_z += (int32_t)(((int64_t)(interp - v->lp_z) * cut_q12) >> 12);
                interp = v->lp_z;
            }

            int32_t env_q15 = v->env_q20 >> 5;
            int32_t sig = (int32_t)(((int64_t)interp * env_q15) >> 15);
            sig = (int32_t)(((int64_t)sig * gain_q15) >> 15);

            out[n * 2]     = clip24((int64_t)out[n * 2] + sig);
            out[n * 2 + 1] = clip24((int64_t)out[n * 2 + 1] + sig);

            uint32_t phase = v->frac_q16 + v->step_q16;
            v->pos += phase >> 16;
            v->frac_q16 = phase & 0xFFFFU;
        }
    }
}

FM1_AUDIO_CODE void cfw_dsp_process(int32_t *output, unsigned master_gain_q7)
{
    (void)master_gain_q7;
    if (!output) return;
    ++block_counter;
    drain_midi_queue();

    /* 1. Render polyphonic pitched/looped K250 SEA5 voices additively into Q23 block */
    render_k250(output);

    /* 2. Feed stereo circular ring capture buffer at 22050 Hz */
    for (unsigned n = 0; n < FM1_BLOCK_FRAMES; ++n) {
        if ((n & 1U) == (ring_downsample_tog & 1U)) {
            int32_t sl = output[n * 2] >> 8;
            int32_t sr = output[n * 2 + 1] >> 8;
            if (sl > 32767) sl = 32767; else if (sl < -32768) sl = -32768;
            if (sr > 32767) sr = 32767; else if (sr < -32768) sr = -32768;
            ring_buf[ring_write_idx * 2]     = (int16_t)sl;
            ring_buf[ring_write_idx * 2 + 1] = (int16_t)sr;
            ring_write_idx = (ring_write_idx + 1U) & RING_MASK;
        }
    }
    ring_downsample_tog ^= 1U;

    /* 3. Apply Punch-In Performance FX over the buffer if engaged */
    unsigned punch = fx_cfg.punch_fx;
    if (punch != punch_latched_mode) {
        punch_latched_mode = (uint8_t)punch;
        if (punch == CFW_PUNCH_STUTTER) {
            uint32_t win = (22050U * 15U) / (dsp_tempo_bpm ? dsp_tempo_bpm : 120U);
            if (win > 1536U) win = 1536U;
            if (win < 256U) win = 256U;
            punch_read_q16 = ((ring_write_idx - win) & RING_MASK) << 16;
            punch_speed_q16 = 32768U;
        } else if (punch == CFW_PUNCH_TAPE_STOP) {
            punch_read_q16 = ((ring_write_idx - 128U) & RING_MASK) << 16;
            punch_speed_q16 = 32768U;
        } else if (punch == CFW_PUNCH_HALF_TIME) {
            punch_read_q16 = ((ring_write_idx - 1024U) & RING_MASK) << 16;
            punch_speed_q16 = 16384U;
        } else if (punch == CFW_PUNCH_BIT_SCATTER) {
            punch_read_q16 = ((ring_write_idx - 512U) & RING_MASK) << 16;
            punch_speed_q16 = 32768U;
        }
    }

    if (punch == CFW_PUNCH_STUTTER || punch == CFW_PUNCH_HALF_TIME || punch == CFW_PUNCH_BIT_SCATTER) {
        uint32_t win = (22050U * 15U) / (dsp_tempo_bpm ? dsp_tempo_bpm : 120U);
        if (punch == CFW_PUNCH_BIT_SCATTER) win >>= 1;
        if (win > 1536U) win = 1536U;
        if (win < 256U) win = 256U;
        uint32_t loop_start = (ring_write_idx - win) & RING_MASK;
        for (unsigned n = 0; n < FM1_BLOCK_FRAMES; ++n) {
            uint32_t ofs = ((punch_read_q16 >> 16) % win);
            if (punch == CFW_PUNCH_BIT_SCATTER && ((n >> 5) & 1U)) ofs = win - 1U - ofs;
            uint32_t idx = (loop_start + ofs) & RING_MASK;
            int32_t l = ((int32_t)ring_buf[idx * 2]) << 8;
            int32_t r = ((int32_t)ring_buf[idx * 2 + 1]) << 8;
            if (punch == CFW_PUNCH_BIT_SCATTER) {
                l = (l >> 14) << 14;
                r = (r >> 14) << 14;
            }
            output[n * 2] = l;
            output[n * 2 + 1] = r;
            punch_read_q16 += punch_speed_q16;
        }
    } else if (punch == CFW_PUNCH_TAPE_STOP) {
        for (unsigned n = 0; n < FM1_BLOCK_FRAMES; ++n) {
            if (punch_speed_q16 > 90U) punch_speed_q16 -= 3U;
            else punch_speed_q16 = 0;
            uint32_t idx = (punch_read_q16 >> 16) & RING_MASK;
            int32_t l = ((int32_t)ring_buf[idx * 2]) << 8;
            int32_t r = ((int32_t)ring_buf[idx * 2 + 1]) << 8;
            int32_t fade = (int32_t)(punch_speed_q16 >> 8);
            output[n * 2]     = (int32_t)(((int64_t)l * fade) >> 7);
            output[n * 2 + 1] = (int32_t)(((int64_t)r * fade) >> 7);
            punch_read_q16 += punch_speed_q16;
        }
    } else if (punch == CFW_PUNCH_WASH_HPF) {
        for (unsigned n = 0; n < FM1_BLOCK_FRAMES; ++n) {
            int32_t l = output[n * 2], r = output[n * 2 + 1];
            wash_lp_l += (l - wash_lp_l) >> 3;
            wash_lp_r += (r - wash_lp_r) >> 3;
            wash_hpf_l = l - wash_lp_l;
            wash_hpf_r = r - wash_lp_r;
            uint32_t tap = (ring_write_idx - 1024U) & RING_MASK;
            output[n * 2]     = clip24((int64_t)wash_hpf_l + (((int64_t)ring_buf[tap * 2]) << 7));
            output[n * 2 + 1] = clip24((int64_t)wash_hpf_r + (((int64_t)ring_buf[tap * 2 + 1]) << 7));
        }
    }

    /* 4. Master Grit FX: Sidechain -> Overdrive -> Bitcrush -> 4-stage Phaser */
    unsigned do_sc     = fx_cfg.sidechain > 0;
    unsigned do_drive  = fx_cfg.drive > 0;
    unsigned do_crush  = fx_cfg.crush > 0;
    unsigned do_phaser = fx_cfg.phaser > 0;
    if (!do_sc && !do_drive && !do_crush && !do_phaser) return;

    uint32_t hold_period = do_crush ? (1U + ((uint32_t)fx_cfg.crush >> 3)) : 1U;
    uint32_t bit_shift   = do_crush ? (10U + (((uint32_t)fx_cfg.crush * 9U) / 100U)) : 0U;
    int32_t drive_gain_q8 = 256 + ((int32_t)fx_cfg.drive * 640) / 100;
    int32_t ph_wet_q8 = ((int32_t)fx_cfg.phaser * 200) / 100;

    for (unsigned n = 0; n < FM1_BLOCK_FRAMES; ++n) {
        int32_t l = output[n * 2];
        int32_t r = output[n * 2 + 1];

        if (sc_env_q15 > 0) {
            if (do_sc) {
                int32_t gain_q15 = 32767 - sc_env_q15;
                l = (int32_t)(((int64_t)l * gain_q15) >> 15);
                r = (int32_t)(((int64_t)r * gain_q15) >> 15);
            }
            sc_env_q15 -= 6;
            if (sc_env_q15 < 0) sc_env_q15 = 0;
        }

        if (do_drive) {
            int64_t dl = ((int64_t)l * drive_gain_q8) >> 8;
            int64_t dr = ((int64_t)r * drive_gain_q8) >> 8;
            int32_t xl = (int32_t)(dl >> 8);
            int32_t xr = (int32_t)(dr >> 8);
            if (xl > 32767) xl = 32767; else if (xl < -32768) xl = -32768;
            if (xr > 32767) xr = 32767; else if (xr < -32768) xr = -32768;
            int32_t x2l = (xl * xl) >> 15;
            int32_t x2r = (xr * xr) >> 15;
            l = (xl - ((xl * x2l) >> 17)) << 8;
            r = (xr - ((xr * x2r) >> 17)) << 8;
        }

        if (do_crush) {
            if (++crush_cnt >= hold_period) {
                crush_cnt = 0;
                crush_hold_l = (l >> bit_shift) << bit_shift;
                crush_hold_r = (r >> bit_shift) << bit_shift;
            }
            l = crush_hold_l;
            r = crush_hold_r;
        }

        if (do_phaser) {
            phaser_phase += 34000U;
            int32_t lfo = fast_sin_q15(phaser_phase);
            int32_t coeff_q14 = 6000 + ((lfo * 5200) >> 15);
            int32_t xl = l + ((ap_fb_l * 3) >> 3);
            int32_t xr = r + ((ap_fb_r * 3) >> 3);
            for (unsigned st = 0; st < 4; ++st) {
                int32_t yl = ((int64_t)-coeff_q14 * xl >> 14) + ap_l[st];
                ap_l[st] = xl + (int32_t)(((int64_t)coeff_q14 * yl) >> 14);
                xl = yl;
                int32_t yr = ((int64_t)-coeff_q14 * xr >> 14) + ap_r[st];
                ap_r[st] = xr + (int32_t)(((int64_t)coeff_q14 * yr) >> 14);
                xr = yr;
            }
            ap_fb_l = clip24(xl >> 1);
            ap_fb_r = clip24(xr >> 1);
            l = clip24((int64_t)l + (((int64_t)xl * ph_wet_q8) >> 8));
            r = clip24((int64_t)r + (((int64_t)xr * ph_wet_q8) >> 8));
        }

        output[n * 2]     = clip24(l);
        output[n * 2 + 1] = clip24(r);
    }
}

/* ============================================================================
 * K250 Flash Bank Slot Management (Control Task, under engine pause)
 * ============================================================================ */
void cfw_k250_unbind_all(void)
{
    k250_bank_ready = 0;
    audio_barrier();
    for (unsigned i = 0; i < K250_VOICES; ++i) k250_v[i].active = k250_v[i].stage = 0;
    memset(k250_slots, 0, sizeof k250_slots);
}

void cfw_k250_bind_slot(unsigned slot, const uint8_t *data, uint32_t bytes,
                        uint32_t frames, const char *name,
                        uint8_t root_meta, uint8_t loop_meta, uint8_t zone_hi)
{
    if (slot >= CFW_K250_SLOTS) return;
    struct k250_slot_info *s = &k250_slots[slot];
    memset(s, 0, sizeof *s);
    if (!data || !frames || bytes < K250_CHUNK_BYTES) return;
    s->data = data;
    s->bytes = bytes;
    s->frames = frames;
    uint8_t root = root_meta & 0x7FU;
    s->root_midi = (root >= 12U && root <= 108U) ? root : 60U;
    s->half_rate = (root_meta >> 7) & 1U;
    s->is_drum = (loop_meta == 255U) ? 1U : 0U;
    s->zone_hi = zone_hi <= 127U ? zone_hi : 0U;
    if (loop_meta >= 1U && loop_meta <= 254U) {
        uint32_t chunks = bytes / K250_CHUNK_BYTES;
        uint32_t loop_chunk = (chunks * (uint32_t)loop_meta) / 255U;
        if (loop_chunk >= chunks) loop_chunk = chunks > 1U ? chunks - 1U : 0U;
        s->loop_start = loop_chunk * K250_CHUNK_FRAMES;
        if (s->loop_start >= frames) s->loop_start = 0;
    }
    if (name && name[0]) {
        for (unsigned i = 0; i < 15U && name[i]; ++i) s->name[i] = name[i];
    } else {
        memcpy(s->name, "K250 SLOT", 9);
    }
}

void cfw_k250_bind_commit(void)
{
    audio_barrier();
    k250_bank_ready = 1U;
}

unsigned cfw_k250_slot_active(unsigned slot)
{
    return (k250_bank_ready && slot < CFW_K250_SLOTS && k250_slots[slot].data) ? 1U : 0U;
}

unsigned cfw_k250_loaded_count(void)
{
    if (!k250_bank_ready) return 0;
    unsigned n = 0;
    for (unsigned i = 0; i < CFW_K250_SLOTS; ++i)
        if (k250_slots[i].data) ++n;
    return n;
}

const char *cfw_k250_slot_name(unsigned slot)
{
    if (slot == CFW_K250_SLOTS) return "DRUM KIT (36+)";
    if (slot > CFW_K250_SLOTS || !k250_bank_ready || !k250_slots[slot].data) return "(EMPTY)";
    return k250_slots[slot].name;
}

unsigned cfw_k250_active_voices(void)
{
    unsigned n = 0;
    for (unsigned i = 0; i < K250_VOICES; ++i)
        if (k250_v[i].active) ++n;
    return n;
}

/* ============================================================================
 * Control API (safe from screen / control task)
 * ============================================================================ */
void cfw_dsp_active_track_set(unsigned track) { if (track < 8U) active_ui_track = (uint8_t)track; }
unsigned cfw_dsp_active_track_get(void) { return active_ui_track; }

void cfw_dsp_init(void)
{
    for (unsigned t = 0; t < 8U; ++t) {
        track_engine[t] = CFW_ENG_K250;
        track_params[t][0] = (uint8_t)(t == 0U ? CFW_K250_SLOTS : (t < CFW_K250_SLOTS ? t : 0U));
        track_params[t][1] = 92U; /* Cutoff */
        track_params[t][2] = 45U; /* Release */
        track_params[t][3] = 50U; /* Tune (0 st) */
    }
    fx_cfg.drive = 0;
    fx_cfg.crush = 0;
    fx_cfg.phaser = 0;
    fx_cfg.sidechain = 0;
    fx_cfg.punch_fx = CFW_PUNCH_OFF;
    fx_cfg.fill_held = 0;
    fx_cfg.usb_mon_gain = 100;
    fx_cfg.usb_rec_mute = 0;
    for (unsigned i = 0; i < CFW_LEARN_TARGETS; ++i) learn_cc[i] = -1;
    learn_armed = CFW_LEARN_NONE;
    cfw_dsp_reset();
}

void cfw_dsp_reset(void)
{
    for (unsigned i = 0; i < K250_VOICES; ++i) k250_v[i].active = k250_v[i].stage = 0;
    for (unsigned i = 0; i < 4; ++i) ap_l[i] = ap_r[i] = 0;
    ap_fb_l = ap_fb_r = sc_env_q15 = crush_hold_l = crush_hold_r = 0;
    wash_hpf_l = wash_hpf_r = wash_lp_l = wash_lp_r = 0;
    midi_q.read = midi_q.write = 0;
}

unsigned cfw_dsp_engine_get(unsigned track)
{
    return track < 8U ? track_engine[track] : CFW_ENG_STOCK;
}

void cfw_dsp_engine_set(unsigned track, unsigned engine)
{
    if (track >= 8U || engine >= CFW_ENG_COUNT) return;
    track_engine[track] = (uint8_t)engine;
}

const char *cfw_dsp_engine_name(unsigned engine)
{
    static const char *const names[CFW_ENG_COUNT] = {
        "STOCK ENGINE", "K250 SAMPLER"
    };
    return engine < CFW_ENG_COUNT ? names[engine] : "STOCK ENGINE";
}

unsigned cfw_dsp_param_get(unsigned track, unsigned idx)
{
    return (track < 8U && idx < 4U) ? track_params[track][idx] : 0U;
}

void cfw_dsp_param_set(unsigned track, unsigned idx, unsigned value)
{
    if (track >= 8U || idx >= 4U) return;
    unsigned maxv = (track_engine[track] == CFW_ENG_K250 && idx == 0U) ? CFW_K250_SLOTS : 100U;
    if (value > maxv) value = maxv;
    track_params[track][idx] = (uint8_t)value;
}

void cfw_dsp_param_edit(unsigned track, unsigned idx, int delta)
{
    if (track >= 8U || idx >= 4U || !delta) return;
    int maxv = (track_engine[track] == CFW_ENG_K250 && idx == 0U) ? (int)CFW_K250_SLOTS : 100;
    int v = (int)track_params[track][idx] + delta;
    if (v < 0) v = 0;
    if (v > maxv) v = maxv;
    track_params[track][idx] = (uint8_t)v;
}

const char *cfw_dsp_param_label(unsigned engine, unsigned idx)
{
    static const char *const k250_l[4]  = {"SLOT", "CUTOFF", "RELEASE", "TUNE"};
    static const char *const stock_l[4] = {"MACRO1", "MACRO2", "MACRO3", "MACRO4"};
    if (idx >= 4U) return "";
    return engine == CFW_ENG_K250 ? k250_l[idx] : stock_l[idx];
}

FM1_AUDIO_CODE void cfw_dsp_fx_get(struct cfw_fx_state *out)
{
    if (out) *out = fx_cfg;
}

void cfw_dsp_fx_set(const struct cfw_fx_state *in)
{
    if (in) fx_cfg = *in;
}

static uint8_t clamp_u8(int v, int lo, int hi)
{
    return (uint8_t)(v < lo ? lo : v > hi ? hi : v);
}

void cfw_dsp_fx_edit(unsigned param, int delta)
{
    if (!delta) return;
    switch (param) {
    case 0: fx_cfg.drive = clamp_u8((int)fx_cfg.drive + delta * 3, 0, 100); break;
    case 1: fx_cfg.crush = clamp_u8((int)fx_cfg.crush + delta * 3, 0, 100); break;
    case 2: fx_cfg.phaser = clamp_u8((int)fx_cfg.phaser + delta * 3, 0, 100); break;
    case 3: fx_cfg.sidechain = clamp_u8((int)fx_cfg.sidechain + delta * 4, 0, 100); break;
    case 4: fx_cfg.punch_fx = clamp_u8((int)fx_cfg.punch_fx + (delta > 0 ? 1 : -1), 0, CFW_PUNCH_COUNT - 1); break;
    case 5: fx_cfg.fill_held = delta > 0 ? 1U : 0U; break;
    case 6: fx_cfg.usb_mon_gain = clamp_u8((int)fx_cfg.usb_mon_gain + delta * 4, 0, 100); break;
    case 7: fx_cfg.usb_rec_mute = delta > 0 ? 1U : 0U; break;
    default: break;
    }
}

const char *cfw_dsp_punch_name(unsigned mode)
{
    static const char *const names[CFW_PUNCH_COUNT] = {
        "OFF", "STUT", "TAPE", "WASH", "HALF", "SCAT"
    };
    return mode < CFW_PUNCH_COUNT ? names[mode] : "OFF";
}

FM1_AUDIO_CODE void cfw_dsp_usb_telemetry(int usb_frames, int usb_written)
{
    uint32_t bc = block_counter ? block_counter : 1U;
    if (usb_frames > 0) usb_rx_last_block = bc;
    if (usb_written > 0) usb_tx_last_block = bc;
}

unsigned cfw_dsp_usb_rx_active(void)
{
    return usb_rx_last_block && (block_counter - usb_rx_last_block) < 40U;
}

unsigned cfw_dsp_usb_tx_active(void)
{
    return usb_tx_last_block && (block_counter - usb_tx_last_block) < 40U;
}

void cfw_dsp_post_midi(unsigned track_mask, uint8_t status, uint8_t d1, uint8_t d2)
{
    unsigned w = midi_q.write;
    if (w - midi_q.read >= MIDI_RING) return;
    midi_q.msg[w & (MIDI_RING - 1U)] =
        (uint32_t)status | ((uint32_t)d1 << 8) | ((uint32_t)d2 << 16) | ((uint32_t)track_mask << 24);
    audio_barrier();
    midi_q.write = w + 1U;
}

/* ============================================================================
 * MIDI Learn Engine
 * ============================================================================ */
void cfw_learn_arm(unsigned target)
{
    learn_armed = (target < CFW_LEARN_TARGETS) ? (uint8_t)target : CFW_LEARN_NONE;
}

unsigned cfw_learn_armed_target(void) { return learn_armed; }

int cfw_learn_get_cc(unsigned target)
{
    return target < CFW_LEARN_TARGETS ? learn_cc[target] : -1;
}

void cfw_learn_clear(unsigned target)
{
    if (target < CFW_LEARN_TARGETS) learn_cc[target] = -1;
}

const char *cfw_learn_target_name(unsigned target)
{
    static const char *const names[CFW_LEARN_TARGETS] = {
        "NONE", "SLOT", "CUTOFF", "RELEASE", "TUNE",
        "DRIVE", "CRUSH", "PHASER", "SIDECHN", "PUNCH FX", "FILL", "USB MON"
    };
    return target < CFW_LEARN_TARGETS ? names[target] : "NONE";
}

static void apply_learned_cc(unsigned track_active, unsigned target, uint8_t val)
{
    unsigned pct = ((unsigned)val * 100U + 63U) / 127U;
    switch (target) {
    case CFW_LEARN_CUTOFF:
        cfw_dsp_param_set(track_active, 0U,
            cfw_dsp_engine_get(track_active) == CFW_ENG_K250 ? ((unsigned)val * CFW_K250_SLOTS) / 127U : pct);
        break;
    case CFW_LEARN_RESO: case CFW_LEARN_DECAY: case CFW_LEARN_MORPH:
        cfw_dsp_param_set(track_active, target - CFW_LEARN_CUTOFF, pct); break;
    case CFW_LEARN_DRIVE:    fx_cfg.drive = (uint8_t)pct; break;
    case CFW_LEARN_CRUSH:    fx_cfg.crush = (uint8_t)pct; break;
    case CFW_LEARN_PHASER:   fx_cfg.phaser = (uint8_t)pct; break;
    case CFW_LEARN_SIDECHAIN:fx_cfg.sidechain = (uint8_t)pct; break;
    case CFW_LEARN_PUNCH_FX: fx_cfg.punch_fx = (uint8_t)((val * CFW_PUNCH_COUNT) >> 7); break;
    case CFW_LEARN_FILL:     fx_cfg.fill_held = val >= 64 ? 1U : 0U; break;
    case CFW_LEARN_USB_MON:  fx_cfg.usb_mon_gain = (uint8_t)pct; break;
    default: break;
    }
}

void cfw_learn_on_cc(unsigned track_active, uint8_t ch, uint8_t cc, uint8_t val)
{
    int16_t sig = (int16_t)(((unsigned)ch << 8) | cc);
    if (learn_armed != CFW_LEARN_NONE) {
        learn_cc[learn_armed] = sig;
        learn_armed = CFW_LEARN_NONE;
    }
    for (unsigned t = 1; t < CFW_LEARN_TARGETS; ++t) {
        if (learn_cc[t] == sig) apply_learned_cc(track_active, t, val);
    }
    if (cc == 80U) fx_cfg.drive = (uint8_t)(((unsigned)val * 100U) / 127U);
    else if (cc == 81U) fx_cfg.crush = (uint8_t)(((unsigned)val * 100U) / 127U);
    else if (cc == 82U) fx_cfg.phaser = (uint8_t)(((unsigned)val * 100U) / 127U);
    else if (cc == 83U) fx_cfg.sidechain = (uint8_t)(((unsigned)val * 100U) / 127U);
    else if (cc == 84U) fx_cfg.punch_fx = (uint8_t)((val * CFW_PUNCH_COUNT) >> 7);
    else if (cc == 85U) fx_cfg.fill_held = val >= 64U ? 1U : 0U;
}

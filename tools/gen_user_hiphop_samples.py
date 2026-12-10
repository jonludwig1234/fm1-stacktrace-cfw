#!/usr/bin/env python3
"""Build the Realistic User-Supplied Hip-Hop Sample Pack (.wav + docs/user_samples.json).

Extracts real studio-recorded acoustic/vintage instruments (Fender P-Bass, Suitcase
Rhodes, Sonor acoustic drums, K250 claps/perc, Hollowbody Jazz Archtop guitar,
Orchestral Harp, Concert Flute, and James Brown funk break chops) into crisp,
zero-latency 32 kHz 16-bit mono WAV files under demos/user_hiphop_samples/ and
packages U01..U07 into docs/user_samples.json.
"""
import base64
import json
import os
import shutil
import struct
import subprocess
import tempfile
import wave

SR = 32000
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
CHUNKS_DIR = os.path.join(ROOT, 'docs', 'k250_chunks')
PACK_DIR = os.path.join(ROOT, 'demos', 'user_hiphop_samples')
OUT_JSON = os.path.join(ROOT, 'docs', 'user_samples.json')


def trim_and_normalize_wav(wav_path, thresh=0.004, max_trim_sec=0.14, peak_target=0.88, fade_out_ms=35.0):
    with wave.open(wav_path, 'rb') as w:
        raw = w.readframes(w.getnframes())
    samples = [x / 32768.0 for x in struct.unpack(f'<{len(raw) // 2}h', raw)]
    n = len(samples)
    max_trim = min(n - 320, int(max_trim_sec * SR))
    start = 0
    while start < max_trim and abs(samples[start]) < thresh:
        start += 1
    start = max(0, start - 16)
    trimmed = samples[start:]

    # Trim trailing silence below -60dB while preserving natural release tail
    end = len(trimmed)
    while end > 640 and abs(trimmed[end - 1]) < 0.0012:
        end -= 1
    trimmed = trimmed[:min(len(trimmed), end + int(0.03 * SR))]

    fi = min(len(trimmed) // 8, int(0.0012 * SR))
    fo = min(len(trimmed) // 4, int((fade_out_ms / 1000.0) * SR))
    for i in range(fi):
        trimmed[i] *= i / max(1, fi)
    for i in range(fo):
        trimmed[len(trimmed) - 1 - i] *= i / max(1, fo)

    pk = max((abs(v) for v in trimmed), default=1e-6)
    sc = peak_target / max(pk, 1e-6)
    pcm = bytearray()
    for v in trimmed:
        iv = max(-32767, min(32767, int(round(v * sc * 32767.0))))
        pcm.extend(struct.pack('<h', iv))
    with wave.open(wav_path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(bytes(pcm))
    return len(trimmed)


SPECS = [
    # (out_file, src_key, web_key, rootMidi, canLoop, isDrum, dur_cap, af_extra)
    ('01_user_upright_bass_eb2.wav',  'f3r_abass_eb2',    'user_pbass',    39, False, False, 2.50, 'bass=g=3.0:f=70:t=q:w=0.65'),
    ('02_user_suitcase_rhodes_g3.wav', 'jrhodes_55',       'user_jrhodes',  55, False, False, 2.60, None),
    ('03_user_sonor_kick.wav',         'sonor_kick',       'user_hh_kick',  36, False, True,  0.45, 'bass=g=4.5:f=62:t=q:w=0.65'),
    ('04_user_sonor_snare.wav',        'sonor_snare',      'user_hh_snare', 38, False, True,  0.48, None),
    ('05_user_sonor_ghost_snare.wav',  'sonor_snare_soft', 'user_hh_rim',   37, False, True,  0.35, None),
    ('06_user_k250_clap.wav',          'k25_clap1',        'user_hh_clap',  39, False, True,  0.30, 'lowpass=f=7200'),
    ('07_user_k2k_clap.wav',           'k2k_clap',         'user_hh_clap2', 40, False, True,  0.32, 'lowpass=f=7200'),
    ('08_user_sonor_hat_closed.wav',   'sonor_hh_closed',  'user_hh_ch',    42, False, True,  0.38, None),
    ('09_user_sonor_hat_open.wav',     'sonor_hh_open',    'user_hh_oh',    46, False, True,  0.85, None),
    ('10_user_sonor_hat_pedal.wav',    'sonor_hh_pedal',   'user_hh_shk',   44, False, True,  0.36, None),
    ('11_user_brush_ghost.wav',        'vsco_brush',       'user_hh_brush', 45, False, True,  0.45, None),
    ('12_user_sonor_crash.wav',        'sonor_crash',      'user_hh_crash', 49, False, True,  1.60, None),
    ('13_user_neosoul_guitar_c4.wav',  'emily_soft_c4',    'user_archtop',  60, False, False, 2.40, None),
    ('14_user_jazz_vibes_c4.wav',      'f3r_vibes_c4',     'user_harp',     60, False, False, 2.60, None),
    ('15_user_concert_flute_a4.wav',   'vsco_flt_a4',      'user_flute',    69, False, False, 2.30, None),
    ('16_user_funk_playnow.wav',       'funk_02jb',        'user_funk_hit1',60, False, True,  1.90, 'highpass=f=180,lowpass=f=5600'),
    ('17_user_funk_funky.wav',         'funk_04jb',        'user_funk_hit2',62, False, True,  1.90, 'highpass=f=180,lowpass=f=5600'),
    ('18_user_funk_getback.wav',       'funk_09jb',        'user_funk_hit3',64, False, True,  1.90, 'highpass=f=180,lowpass=f=5600'),
]


def main():
    os.makedirs(PACK_DIR, exist_ok=True)
    for fn in os.listdir(PACK_DIR):
        if fn.endswith('.wav'):
            os.remove(os.path.join(PACK_DIR, fn))

    manifest = json.load(open(os.path.join(CHUNKS_DIR, 'manifest.json'), 'r', encoding='utf-8'))
    chunks = {}

    web_pack = {
        'version': 3,
        'sampleRate': SR,
        'instruments': [
            {
                'id': 901,
                'name': 'U01: USER Upright Bass',
                'cat': 'USER',
                'type': 'user_melodic',
                'sampleKey': 'user_pbass',
                'rootMidi': 39,
                'canLoop': False,
                'att': 0.005,
                'dec': 2.3,
                'cut': 2900,
                'res': 0.85,
                'fav': True,
                'sourceFile': 'demos/user_hiphop_samples/01_user_upright_bass_eb2.wav',
            },
            {
                'id': 902,
                'name': 'U02: USER Suitcase Rhodes',
                'cat': 'USER',
                'type': 'user_melodic',
                'sampleKey': 'user_jrhodes',
                'rootMidi': 55,
                'canLoop': False,
                'att': 0.002,
                'dec': 2.6,
                'cut': 5800,
                'res': 0.75,
                'fav': True,
                'sourceFile': 'demos/user_hiphop_samples/02_user_suitcase_rhodes_g3.wav',
            },
            {
                'id': 903,
                'name': 'U03: USER Hip-Hop Kit',
                'cat': 'USER',
                'type': 'user_kit',
                'sampleKey': 'user_hh_kick',
                'rootMidi': 36,
                'canLoop': False,
                'isDrum': True,
                'att': 0.001,
                'dec': 0.70,
                'cut': 10800,
                'res': 0.75,
                'fav': True,
                'kitMap': {
                    '35': 'user_hh_kick',
                    '36': 'user_hh_kick',
                    '37': 'user_hh_rim',
                    '38': 'user_hh_snare',
                    '39': 'user_hh_clap',
                    '40': 'user_hh_clap2',
                    '42': 'user_hh_ch',
                    '44': 'user_hh_shk',
                    '45': 'user_hh_brush',
                    '46': 'user_hh_oh',
                    '49': 'user_hh_crash',
                },
                'sourceFile': 'demos/user_hiphop_samples/03_user_sonor_kick.wav',
            },
            {
                'id': 904,
                'name': 'U04: USER Neo-Soul Guitar',
                'cat': 'USER',
                'type': 'user_melodic',
                'sampleKey': 'user_archtop',
                'rootMidi': 60,
                'canLoop': False,
                'att': 0.004,
                'dec': 2.2,
                'cut': 4800,
                'res': 0.8,
                'jazzGuitarFx': True,
                'vibratoRate': 4.6,
                'vibratoDepth': 6,
                'vibratoDelay': 0.30,
                'fav': True,
                'sourceFile': 'demos/user_hiphop_samples/13_user_neosoul_guitar_c4.wav',
            },
            {
                'id': 905,
                'name': 'U05: USER Jazz Vibes',
                'cat': 'USER',
                'type': 'user_melodic',
                'sampleKey': 'user_harp',
                'rootMidi': 60,
                'canLoop': False,
                'att': 0.003,
                'dec': 2.5,
                'cut': 7400,
                'res': 0.75,
                'fav': True,
                'sourceFile': 'demos/user_hiphop_samples/14_user_jazz_vibes_c4.wav',
            },
            {
                'id': 906,
                'name': 'U06: USER Concert Flute',
                'cat': 'USER',
                'type': 'user_melodic',
                'sampleKey': 'user_flute',
                'rootMidi': 69,
                'canLoop': False,
                'att': 0.032,
                'dec': 2.3,
                'cut': 7800,
                'res': 0.7,
                'vibratoRate': 4.8,
                'vibratoDepth': 9,
                'vibratoDelay': 0.22,
                'fav': True,
                'sourceFile': 'demos/user_hiphop_samples/15_user_concert_flute_a4.wav',
            },
            {
                'id': 907,
                'name': 'U07: USER Crate Soul Chops',
                'cat': 'USER',
                'type': 'user_kit',
                'sampleKey': 'user_funk_hit1',
                'rootMidi': 60,
                'canLoop': False,
                'isDrum': True,
                'att': 0.004,
                'dec': 1.85,
                'cut': 6800,
                'res': 0.75,
                'fav': True,
                'kitMap': {
                    '60': 'user_funk_hit1',
                    '62': 'user_funk_hit2',
                    '64': 'user_funk_hit3',
                },
                'sourceFile': 'demos/user_hiphop_samples/16_user_funk_playnow.wav',
            },
        ],
        'samples': {},
        'meta': {},
    }

    disk_manifest = {'sampleRate': SR, 'files': []}
    tmp_dir = tempfile.mkdtemp(prefix='fm1_user_real_')
    try:
        for out_file, src_key, web_key, root_midi, can_loop, is_drum, dur_cap, af_extra in SPECS:
            ci = manifest[src_key]
            if ci not in chunks:
                chunks[ci] = json.load(open(os.path.join(CHUNKS_DIR, f'chunk_{ci:02d}.json'), 'r', encoding='utf-8'))
            hdr, b64 = chunks[ci][src_key].split(',', 1)
            ext = 'wav' if 'wav' in hdr else 'mp3'
            in_path = os.path.join(tmp_dir, f'{src_key}.{ext}')
            with open(in_path, 'wb') as f:
                f.write(base64.b64decode(b64))

            wav_path = os.path.join(PACK_DIR, out_file)
            cmd = ['ffmpeg', '-y', '-loglevel', 'error', '-i', in_path, '-ac', '1', '-ar', str(SR), '-t', str(dur_cap)]
            if af_extra:
                cmd += ['-af', af_extra]
            cmd.append(wav_path)
            subprocess.run(cmd, check=True)
            frames = trim_and_normalize_wav(wav_path, peak_target=0.88 if is_drum else 0.86, fade_out_ms=28.0 if is_drum else 45.0)
            raw_bytes = open(wav_path, 'rb').read()
            web_pack['samples'][web_key] = 'data:audio/wav;base64,' + base64.b64encode(raw_bytes).decode('ascii')
            web_pack['meta'][web_key] = {
                'file': out_file,
                'rootMidi': root_midi,
                'canLoop': can_loop,
                'isDrum': is_drum,
                'frames': frames,
            }
            disk_manifest['files'].append({
                'file': out_file,
                'key': web_key,
                'sourceKey': src_key,
                'rootMidi': root_midi,
                'canLoop': can_loop,
                'isDrum': is_drum,
                'bytes': len(raw_bytes),
            })
            print(f"  {out_file:32s} {frames:5d} frames ({len(raw_bytes)/1024:5.1f} KB)")
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)

    with open(os.path.join(PACK_DIR, 'manifest.json'), 'w', encoding='utf-8') as f:
        json.dump(disk_manifest, f, indent=2)
    with open(OUT_JSON, 'w', encoding='utf-8') as f:
        json.dump(web_pack, f, separators=(',', ':'))
    print(f"Wrote {OUT_JSON} ({os.path.getsize(OUT_JSON)/1024:.1f} KB)")


if __name__ == '__main__':
    main()

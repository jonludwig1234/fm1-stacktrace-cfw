#!/usr/bin/env python3
"""Export all 4 full-length authentic FM-1 Stack Trace demo songs into docs/k250_demos.json
so the live Web Studio Jukebox plays the complete compositions with
each event's exact Kurzweil K250 multi-sampled instrument or synth engine.
"""
import json
import os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SRC_DIR = os.environ.get('FM1_CAMPAIGN_DIR', '/home/jon/projects/fm1_campaign')
OUT_PATH = os.path.join(ROOT, 'docs', 'k250_demos.json')

SONGS = [
    {
        'id': 0,
        'name': '1. Beethoven Orchestra',
        'file': 'beethoven3_events.json',
        'bpm': 132,
        'reverbNorm': 0.42,
        'vols': [0.88, 0.80, 0.80, 0.94, 0.78, 0.78, 0.82, 0.58],
        'pans': [-0.52, 0.34, 0.16, -0.14, -0.26, 0.24, -0.40, 0.04],
        'tracks': ['K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250'],
    },
    {
        'id': 1,
        'name': '2. Jazz Big-Band',
        'file': 'jazz_events.json',
        'bpm': 140,
        'reverbNorm': 0.26,
        'vols': [0.96, 0.94, 0.82, 0.88, 0.92, 0.94, 0.92, 0.78],
        'pans': [0.02, -0.04, -0.44, -0.06, -0.28, 0.26, 0.16, 0.46],
        'tracks': ['K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250'],
    },
    {
        'id': 2,
        'name': '3. Stars & Stripes March',
        'file': 'march_events.json',
        'bpm': 132,
        'reverbNorm': 0.36,
        'vols': [0.98, 1.04, 1.06, 0.72, 1.00, 0.90, 0.88, 0.98],
        'pans': [-0.06, 0.04, -0.52, 0.50, -0.58, 0.52, -0.34, 0.40],
        'tracks': ['K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250'],
    },
    {
        'id': 3,
        'name': '4. K250 Sacred & Winter Suite',
        'file': 'mixed_events.json',
        'bpm': 96,
        'reverbNorm': 0.48,
        'vols': [0.88, 0.88, 0.82, 0.90, 0.80, 0.82, 0.84, 0.80],
        'pans': [-0.10, 0.00, 0.06, -0.14, 0.16, 0.00, -0.18, 0.00],
        'tracks': ['K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250'],
    },
    {
        'id': 4,
        'name': '5. Modern Hip-Hop (User Samples)',
        'file': 'hiphop_events.json',
        'bpm': 88,
        'reverbNorm': 0.34,
        'vols': [1.10, 1.04, 0.74, 0.78, 0.66, 0.72, 0.46, 0.84],
        'pans': [0.00, 0.00, -0.22, 0.28, -0.10, 0.24, -0.16, 0.14],
        'tracks': ['K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250', 'K250'],
    },
    {
        'id': 5,
        'name': '6. Metal Trap Fusion',
        'file': 'metal_trap_events.json',
        'bpm': 140,
        'reverbNorm': 0.22,
        'vols': [1.68, 0.78, 1.48, 1.40, 1.38, 1.28, 1.24, 2.35],
        'pans': [0.00, 0.00, -0.16, 0.16, -0.38, 0.32, -0.28, 0.20],
        'tracks': ['K250', 'B303', 'K250', 'K250', 'DX7', 'K250', 'K250', 'D808'],
    },
]

ENG_MAP = {
    'k250': 'K250',
    'user': 'USER',
    '808sub': '808SUB',
    '303': 'B303',
    '808': 'D808',
    '909': 'D909',
    'fm': 'DX7',
    'va': 'VA',
    'sid': 'SID',
    'gran': 'GRAN',
}

demos_out = []
total_notes = 0

for s in SONGS:
    src = os.path.join(SRC_DIR, s['file'])
    raw = json.load(open(src, 'r', encoding='utf-8'))['events']
    notes = []
    max_t = 0.0
    for e in raw:
        t_on = round(max(0.0, float(e['tOn'])), 3)
        t_off = float(e['tOff'])
        dur = round(max(0.04, min(6.0, t_off - t_on)), 3)
        bus = max(0, min(7, int(e.get('bus', 0))))
        raw_midi = int(e['midi'])
        eng = ENG_MAP.get(str(e.get('eng', 'k250')).lower(), 'K250')
        p_idx = int(e.get('presetIdx', 0))
        if eng == 'GRAN' and 1 <= raw_midi <= 8:
            midi = 48 + (raw_midi - 1) * 2
        else:
            midi = max(21, min(108, raw_midi))
        vel = max(1, min(127, int(round(min(1.0, max(0.01, float(e['vel']))) * 127.0))))
        # Compact tuple: [tOn, bus, midi, vel, dur, presetIdx] for K250,
        # or [tOn, bus, midi, vel, dur, engCode, patchOrParam] for synth engines
        if eng == 'K250':
            ex = int(e.get('extraIdx', 0) or 0)
            if ex:
                notes.append([t_on, bus, midi, vel, dur, p_idx, ex])
            else:
                notes.append([t_on, bus, midi, vel, dur, p_idx])
        else:
            notes.append([t_on, bus, midi, vel, dur, eng, p_idx])
        if t_on + dur > max_t:
            max_t = t_on + dur
    notes.sort(key=lambda x: x[0])
    total_notes += len(notes)
    demos_out.append({
        'id': s['id'],
        'name': s['name'],
        'bpm': s['bpm'],
        'reverbNorm': s['reverbNorm'],
        'vols': s['vols'],
        'pans': s['pans'],
        'durSec': round(max_t + 0.8, 1),
        'tracks': s['tracks'],
        'notes': notes,
    })
    print(f"  {s['name']:30s}: {len(notes):5d} notes, {max_t:.1f}s")

with open(OUT_PATH, 'w', encoding='utf-8') as f:
    json.dump(demos_out, f, separators=(',', ':'))

print(f"Wrote {OUT_PATH} ({os.path.getsize(OUT_PATH)/1024:.1f} KB, {total_notes} total notes)")

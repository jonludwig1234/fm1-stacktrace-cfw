# M-VAVE FM-1 Stack Trace CFW — Getting Started Guide & Complete User's Manual

> **Firmware (`v1.2.0-stacktrace`):** `FM1_K250_STACKTRACE.fwsc` (`build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc`, `524,852 B`, AC791N PI32v2)  
> **Web Workstation:** [Live Studio](https://jonludwig1234.github.io/fm1-stacktrace-cfw/) · Offline Bundle `FM1_Web_Workstation.html`

---

## 1. Quick-Start Overview: What Stack Trace CFW Adds

FM-1 Stack Trace Custom Firmware expands the pocket **M-VAVE FM-1** (`1,024 KB` ROM / `~511 KB` internal RAM / ST7789 `240×240` IPS LCD) alongside a companion **Web Audio & WebMIDI Studio** cleanly in any Chromium/Firefox/Safari browser:

- **7 Live Polyphonic Synth Engines**:
  - Hardware & Web DSP: **K250 Sampler** (polyphonic chromatic sampler), **DX7 FM** (6-op / 32 algorithms + `.SYX`), **VA Poly** (dual-DCO SuperSaw + resonant SVF), **TB-303** (acid mono bass + accent/slide), **TR-808 / TR-909** (drum kits), **C64 SID** (6581 chiptune pulse/tri/arp), **Granular** (real-time stereo scatter cloud).
- **23 Kurzweil K250/K2000 ROM Instruments + User Sampled Instruments**:
  - Includes `U01–U07` acoustic Hip-Hop starter samples + drag-and-drop **User Sample Importer** (`.wav`, `.mp3`, `.ogg`, `.flac`, `.m4a`, `.aif`) + **USB WebMIDI K250 Flash Bank Manager** (`16` slots, `SEA5` compressed into `456 KiB` hardware Flash).
- **128-Step Pro Sequencer**: Bank A (`1–64`) & Bank B (`65–128`), per-step **Probability** (`12%–100%`), **Conditionals** (`1:2`, `2:2`, `1:4`, `4:4`, `FILL`, `!FILL`, `1ST`), **`1×–4×` Ratchets**, plus **Euclidean** & **303 Acid** generators.
- **Live Performance & Sound Tools**: **8-Scene Clip Launcher**, **Zero-Flash-Write Sample Slicer** (`2/4/8` pads), **Grit & Punch FX** (`Overdrive`, `Bitcrush`, `Phaser`, `Sidechain Pump`, `STUTTER`, `TAPE STOP`, `WASH HPF`, `HALF-TIME`, `BIT SCATTER`), **MIDI CC Learn** (`CC 80–85`), and **6 Built-in Showcase Demos**.

---

## 2. Getting Started: Safe Backup, Flashing & Rollback

### Step 1 — Back Up Existing Stock Data
1. Connect your FM-1 via USB-C and open the [M-VAVE FM-1 Workbench](https://open.m-vave.com/fm1-workbench).
2. Export and save local copies of your **Projects**, **Sample Bank**, and **DX7 Voice Banks A–D**.

### Step 2 — Download & Verify Release Checksum
Download `FM1_K250_STACKTRACE.fwsc` and `SHA256SUMS.txt` from [GitHub Releases](https://github.com/jonludwig1234/fm1-stacktrace-cfw/releases/latest) and verify integrity before flashing:

```bash
sha256sum -c SHA256SUMS.txt
```

### Step 3 — Flash Stack Trace CFW
1. Inside the Workbench, go to **Firmware Update → Local File** and select `FM1_K250_STACKTRACE.fwsc`.
2. Leave USB connected and power uninterrupted until the boot splash screen **`STACK TRACE PRESENTS // K250 SIMULATOR`** appears on the `240×240` LCD.

### Rolling Back to Stock Firmware
Open the official M-VAVE Workbench at any time, flash stock **V14 / V15**, and reload your exported Projects, Samples, and DX7 Banks A–D backups.

---

## 3. Hardware Control Grammar (`240×240` LCD & Panel)

### Physical Panel Layout
- **7 Rotary Encoders**:
  - `ENC0` (`K1` Select): Active Track (`T1–T8`) or list cursor
  - `ENC1` (`K2` Page/Tempo): Tempo BPM on `HOME`, or tab switch (`1/6 .. 6/6`) inside workspaces
  - `ENC2–ENC5` (`K3–K6` Macros): Adjust the 4 parameters pinned along the bottom LCD bar (hold `HOME + ENC2–5` for coarse `±10` steps)
  - `ENC6` (`K7` Value): Scroll presets / switch engines / adjust selected values
- **Key Shortcuts**:
  - **`HOME`** (Tap): Always returns safely to `OVERVIEW` without side effects and cancels confirmation prompts
  - **`HOME + PLAY`**: **All-Notes-Off Panic** + rewind
  - **`HOME + SAVE`**: **Undo / Redo**
  - **`HOME + SEQ`**: **Tap Tempo**
  - **`HOME + EDIT`**: Jump directly into **`CFW PRO LAB`** (`cfw_tab 0..5`)
  - **`27 Mini Keys (F3–G5)`**: Play active track live (`OCT-`/`OCT+` shifts `-2..+2`); in Step Grid keys `1–16` toggle steps; in `CFW SCENES` keys `1–8` launch scenes

### `CFW PRO LAB` (`HOME + EDIT`, Encoders `K2` Tab / `K7` Value / `SAVE` Action)
| Tab | Name | What It Controls | Key Action |
| :--- | :--- | :--- | :--- |
| **`1/6 ENGINES`** | Sound Engine Switcher | Cycles `STOCK`, `K250 SAMPLER`, `VA POLY`, `TR-909`, `C64 SID`, `GRANULAR` (`K7`), and tweaks 4 Q23 parameters (`K3–K6`) | `SAVE` toggles `128-STEP` track length |
| **`2/6 GEN/128`** | Euclidean & 303 Generator | Switches `EUCLID` (`Pulses / Steps / Rotate`) or `ACID` (`Density / Scale / Root`) | `OCT+`/`OCT-` toggles `64/128`; `SAVE` generates pattern |
| **`3/6 SLICER`** | Zero-Flash-Wear Slicer | Chooses Flash slot `1–8`, slices `2 / 4 / 8`, and `START% / END%` trim | `SAVE` binds slices to pads `1–8` with **zero flash wear**; `REC` builds groove |
| **`4/6 SCENES`** | 8-Scene Clip Launcher | Selects scene `S1–S8`, Bank `A/B`, and pattern length | `SAVE` captures snapshot; `Keys 1–8` launch live |
| **`5/6 MIDI LRN`** | External MIDI CC Learn | Picks target (`DRIVE`, `CRUSH`, `PHASER`, `SIDECHN`, `PUNCH FX`, `FILL`, `USB MON`) | `SAVE` arms/cancels learn; `CC 80–85` pre-mapped |
| **`6/6 DEMOS`** | K250 Showcase Jukebox | Selects among all `6` built-in 24-PPQN MIDI showcase demos | `SAVE` starts/stops hardware playback |

---

## 4. Practical Workflows & Use Cases (Web Studio + Hardware)

### Workflow A — Building & Flashing a Custom Sample Pack (Web Studio → Hardware Flash)
1. **Launch Web Studio**: Open [https://jonludwig1234.github.io/fm1-stacktrace-cfw/](https://jonludwig1234.github.io/fm1-stacktrace-cfw/) or double-click `FM1_Web_Workstation.html` offline.
2. **Import Your Own Audio (`+ Import User Sample` / `⬆ USER SAMPLES`)**:
   - Drag and drop `.wav`, `.mp3`, `.ogg`, `.flac`, `.m4a`, or `.aif` audio files anywhere onto the preset browser (or click `+ Import User Sample`).
   - Open the **`⬆ USER SAMPLES`** drawer to rename instruments, set exact **Root MIDI** note, choose **`Loop` / `1-Shot` / `Drum`**, replace starter slots `U01–U07`, and immediately audition chromatically on your keyboard or inside **Demo 5 (`Modern Hip-Hop`)**.
3. **Curate & Flash Hardware Bank (`⚡ FM-1 K250 BANK`)**:
   - Open **`⚡ FM-1 K250 BANK`** (curates up to **16 instruments** into the hardware's `456 KiB` SEA5 Flash partition, selecting presets from `23` K250 ROM + `USER` instruments and quality mode `16k / 32k`).
   - Connect FM-1 over USB, grant WebMIDI permission, and click **Flash to Hardware** (or **Export `.fm1bank`** for offline backup). On hardware, switch any track to **`K250 SAMPLER`** in `CFW PRO LAB 1/6`.

### Workflow B — 128-Step Beatmaking, Polyrhythms & Zero-Wear Chops
1. **Layer Multi-Engine Tracks (`T1–T8`)**: Assign `K250 SAMPLER` for acoustic drums/piano/guitar, `TB-303` or `808SUB` for bass, `VA POLY` / `DX7 FM` for chords/leads, and `GRANULAR` or `C64 SID` for texture.
2. **Program Deep Patterns (`2 · 128-STEP SEQ`)**:
   - Toggle between `Bank A (1–64)` and `Bank B (65–128)`, set per-step probability (`12%–100%`), conditionals (`1:2`, `FILL`, `1ST`), and ratchets (`1×–4×`), or seed grooves instantly with **Euclidean Rhythm** / **303 Acid** generators.
3. **Chop Samples Live Without Wearing Flash**:
   - On hardware (`CFW PRO LAB 3/6 SLICER`), pick a loaded sample slot, set `4` or `8` slices, set `START%` and `END%`, and press `SAVE` to split transients instantaneously in RAM.

### Workflow C — Live Performance Drops, FX & Mixdown
1. **Shape Energy With Grit & Punch FX**: Dial **Overdrive**, **Bitcrush**, **Phaser**, and **Sidechain Pump**, then perform live fills using **`STUTTER`**, **`TAPE STOP`**, **`WASH HPF`**, **`HALF-TIME`**, **`BIT SCATTER`**, or external controller knobs mapped in `5/6 MIDI LRN` (`CC 80–85`).
2. **Capture Sections With 8 Scenes**: Store mute masks, tempo, Bank A/B state, and track engines across `S1–S8`, triggering drops smoothly via keys `1–8`.
3. **Mix & Audition Across the 8-Bus Stage Mixer (`3 · 8-BUS MIXER`)**: Balance track faders, Mute/Solo stems, and play any of the **`6 DEMO SONGS`** (`Beethoven Orchestra`, `Jazz Big-Band`, `Stars & Stripes March`, `K250 Sacred & Winter Suite`, `Modern Hip-Hop`, `Metal Trap Fusion`) directly in the browser or on FM-1 hardware (`CFW PRO LAB 6/6 DEMOS`).

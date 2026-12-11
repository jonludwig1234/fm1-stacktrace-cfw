# M-VAVE FM-1 Stack Trace CFW — Getting Started Guide & User's Manual

> **Firmware File:** `FM1_K250_STACKTRACE.fwsc` (`v1.2.0-stacktrace`)  
> **Browser App:** [Open FM-1 Web Studio](https://jonludwig1234.github.io/fm1-stacktrace-cfw/) (or open `FM1_Web_Workstation.html` offline — no install needed)

---

## 1. What This Upgrade Gives Your M-VAVE FM-1

Out of the box, the pocket **M-VAVE FM-1** is a 6-operator FM synth. **Stack Trace Custom Firmware** expands it with new instruments, effects, longer patterns, and a matching browser app:

- **7 Playable Sound Engines**: Switch any of the 8 tracks between realistic **Sampled Instruments** (pianos, strings, brass, organs, choirs, guitars — plus your own WAV/MP3 files), **Classic DX7 FM**, **Analog-Style Polysynth**, **303 Acid Bass**, **808/909 Drum Kits**, **Retro 8-Bit Chip**, and **Ambient Granular Clouds**.
- **23 Built-In Studio Instruments + 7 Starter Custom Samples**: Includes grand piano, upright bass, Rhodes electric piano, orchestral strings, jazz brass, drums, and more—plus drag-and-drop sample importing from your browser.
- **8-Bar Step Sequencer (`128 Steps`)**: Write longer grooves across Bank A (`1–64`) and Bank B (`65–128`), add quick drum rolls/ratchets (`1×–4×`), subtle randomness so loops sound human, or auto-generate rhythms in seconds.
- **Quick Sample Slicing**: Split any sample already on your FM-1 into `2`, `4`, or `8` playable drum chops cleanly across the keys—instantly, without modifying saved flash memory.
- **Live Effects & Performance**: Add grit (`Overdrive`, `Bitcrush`), movement (`Phaser`, `Pump`), and DJ-style drop effects (`Stutter`, `Tape Stop`, `Wash`, `Half-Time`), save up to **8 Song Scenes** (`verse`, `chorus`, `drop`), balance levels in an **8-Track Mixer**, and play **6 Built-In Showcase Songs** straight on the hardware or in your browser.

---

## 2. Getting Started: Backup, Update & Rollback

### Step 1 — Back Up Your Existing Synth
1. Connect your M-VAVE FM-1 to your computer with a USB-C cable and open the [M-VAVE FM-1 Workbench](https://open.m-vave.com/fm1-workbench) in Chrome or Edge.
2. Export and save your **Projects**, **Samples**, and **DX7 Sound Banks A–D** somewhere safe on your computer.

### Step 2 — Install the Custom Firmware
1. Download `FM1_K250_STACKTRACE.fwsc` from [GitHub Releases](https://github.com/jonludwig1234/fm1-stacktrace-cfw/releases/latest).
2. In the M-VAVE Workbench, open **Firmware Update → Local File** and pick `FM1_K250_STACKTRACE.fwsc`.
3. Leave the USB cable plugged in until the FM-1 reboots and shows **`STACK TRACE PRESENTS // K250 SIMULATOR`** on its screen.

### Returning to Official Stock Firmware
You can go back anytime: open the M-VAVE Workbench, flash the official stock firmware (**V14 or V15**), and reload your saved backup files.

---

## 3. Finding Your Way Around the Hardware Panel

All the controls match the labels printed right on your M-VAVE FM-1:

- **Left Side Knobs & Octave Buttons**:
  - **`MASTER`**: Overall headphone/speaker volume.
  - **`SELECT`**: Choose Tracks (`T1–T8`) or scroll through menu lists.
  - **`PRESETS`**: Browse instruments and sounds.
  - **`ALGORITHM`**: Switch pages or pick FM/sound-engine modes.
  - **`OCT-` / `OCT+`**: Shift the keyboard down or up by octaves.
- **Top-Right Knobs (`KNOB 1` – `KNOB 4`)**:
  - Always control the 4 dials shown at the bottom of the screen (`Filter`, `Resonance`, `Decay`, `Tuning`, etc.). Hold `HOME` while turning for faster big jumps.
- **Shortcut Combos**:
  - **Tap `HOME`**: Jump safely back to the main screen anytime without losing your spot.
  - **Hold `HOME + PLAY`**: Stop all stuck notes immediately and rewind.
  - **Hold `HOME + SAVE`**: Undo or redo your last edit.
  - **Hold `HOME + SEQ`**: Tap out your own tempo live.
  - **Hold `HOME + EDIT`**: Opens the **Extra Features Menu (`CFW PRO LAB`)** with 6 pages below.
- **27 Silicone Pill Keys**: Play notes and chords live, toggle sequencer steps when editing a beat, or trigger Scenes `1–8` live.

### Inside the Extra Features Menu (`HOME + EDIT`)
Turn `SELECT` / `PRESETS` to move between the 6 pages, `KNOB 1–4` to tweak settings, and `SAVE` to apply:

| Page | What It Does | Quick Tip |
| :--- | :--- | :--- |
| **`1/6 ENGINES`** | Pick the sound type for the active track (Sampled Instruments, Analog Synth, 909 Drums, 8-Bit Chip, Granular Cloud) | Press `SAVE` to stretch the track from 4 bars (`64`) to 8 bars (`128`) |
| **`2/6 GEN/128`** | Auto-create drum beats (`Euclidean`) or bubbling `303 Acid` basslines in one click | Press `SAVE` to generate a fresh pattern immediately |
| **`3/6 SLICER`** | Chop any loaded sample slot (`1–8`) into `2`, `4`, or `8` pads with custom start/end trim | Press `SAVE` to spread the chops across your keys right away |
| **`4/6 SCENES`** | Save up to `8` song sections (muted tracks, tempo, active patterns) | Press `SAVE` to store; tap keys `1–8` to switch sections live |
| **`5/6 MIDI LRN`** | Link knobs on an external MIDI keyboard to Filter, Drive, Crush, Phaser, or Drop Effects | Pick an effect, press `SAVE`, and wiggle any external knob |
| **`6/6 DEMOS`** | Play all `6` built-in showcase songs right from the FM-1 | Press `SAVE` to start or stop playback |

---

## 4. Hardware Capabilities & Everyday Workflows

### Workflow 1 — Switching Sound Engines, Generating Beats & Slicing on Hardware
1. **Pick Any of the 7 Sound Engines (`HOME + EDIT → 1/6 ENGINES`)**:
   - Turn `PRESETS` / `SELECT` to scroll, or turn `ALGORITHM` inside `1/6 ENGINES` to swap the active track between **Sampled Instruments (`K250 SAMPLER`)**, **Analog Polysynth (`VA POLY`)**, **Acid Bass**, **Classic DX7 FM**, **909/808 Drums**, **8-Bit Chip (`C64 SID`)**, and **Granular Cloud (`GRANULAR`)**.
   - Press `SAVE` inside `1/6 ENGINES` to stretch the track from 4 bars (`64` steps) to 8 bars (`128` steps).
2. **Generate Beats & Basslines in Seconds (`2/6 GEN/128`)**:
   - Use `KNOB 1` to switch between **Euclidean Drums** and **303 Acid**, shape the rhythm with `KNOB 2–4`, and tap `SAVE` to generate a pattern instantly.
3. **Chop Samples Across Keys 1–8 (`3/6 SLICER`)**:
   - Pick any loaded sample (`KNOB 1`), choose `2`, `4`, or `8` pads (`KNOB 2`), trim Start/End with `KNOB 3–4`, and press `SAVE` to play chops across keys `1–8`—or tap `REC` to build a quick beat.

### Workflow 2 — Performing Live: Effects, Song Scenes & Showcase Songs
1. **Dial Grit & Drop Effects (`FX` & `HOME + EDIT → 5/6 MIDI LRN`)**: Add **Overdrive**, **Bitcrush**, **Phaser**, and **Pump**—plus live drop buttons (**Stutter**, **Tape Stop**, **Wash**, **Half-Time**)—or map knobs on an external MIDI keyboard (`5/6 MIDI LRN`).
2. **Save & Trigger Song Sections (`4/6 SCENES`)**: Press `SAVE` to store up to **8 Scenes** (`S1–S8` with track mutes and tempo), then tap keys `1–8` live to jump from verse to drop.
3. **Play Built-In Showcase Songs Unplugged (`6/6 DEMOS`)**: Select any of the **6 Showcase Songs** (*Orchestra*, *Jazz Big-Band*, *March*, *Sacred & Winter Suite*, *Modern Hip-Hop*, and *Metal Trap Fusion*) and press `SAVE` to play right on the hardware.

### Workflow 3 — Loading Your Own Samples Over USB (Companion Browser App)
1. Open [FM-1 Web Studio](https://jonludwig1234.github.io/fm1-stacktrace-cfw/) (or double-click `FM1_Web_Workstation.html`) in Chrome or Edge.
2. **Import Audio (`⬆ USER SAMPLES`)**: Drag and drop any `.wav`, `.mp3`, `.ogg`, or `.flac` sound file onto the preset list, set a starting note or loop mode, and test it live.
3. **Send to Hardware (`⚡ FM-1 K250 BANK`)**: Pick up to **32 sample slots** (`436 KiB` flash bank — enough to fit all 23 built-in studio instruments + 7 starter user samples at once via **All 30 Studio**, or add **3-Zone Multi-Sample Keygroups** via **`＋ Keygroup (3×)`** for realistic Low/Mid/High piano and string splits!), or load a ready-made `.fm1bank` genre pack from [`demos/banks/`](../demos/banks/), plug in USB-C, click **⚡ Flash to FM-1**, then unplug and play them anywhere on `K250 SAMPLER`.

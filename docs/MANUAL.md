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

## 4. Three Everyday Workflows

### Workflow 1 — Putting Your Own Samples Onto the FM-1
1. Open the [Web Studio](https://jonludwig1234.github.io/fm1-stacktrace-cfw/) (or double-click `FM1_Web_Workstation.html`) in Chrome or Edge.
2. **Import Audio (`⬆ USER SAMPLES`)**:
   - Drag and drop any `.wav`, `.mp3`, `.ogg`, or `.flac` sound file directly onto the preset list.
   - Click **`⬆ USER SAMPLES`** to rename it, choose whether it loops smoothly or plays as a one-shot/drum hit, and test it on your computer keyboard or the Hip-Hop demo.
3. **Send to Hardware (`⚡ FM-1 K250 BANK`)**:
   - Click **`⚡ FM-1 K250 BANK`** to pick up to **16 instruments** (built-in pianos/strings + your own custom samples).
   - Plug in your FM-1 over USB, allow browser MIDI access when asked, and click **Flash to Hardware**. Switch any FM-1 track to **`K250 SAMPLER`** to play them unplugged!

### Workflow 2 — Building Full Beats & Chops (`7` Sounds + `128-Step` Sequencer)
1. **Layer Different Sounds Across 8 Tracks**: Put drums on Track 1, acid or 808 bass on Track 2–3, warm chords on Track 4, and lead/texture on Tracks 5–8.
2. **Write Longer Beats (`2 · 128-STEP SEQ`)**: Switch between **Bank A** (bars 1–4) and **Bank B** (bars 5–8). Add quick `2×–4×` snare/hi-hat rolls (`Ratchets`) or set occasional hits (`50%` chance, `1:2` bar) so your beat evolves naturally.
3. **Slice Samples on the Fly**: Use **`3/6 SLICER`** on the hardware to split any vocal or drum loop across 4 or 8 pads and tap out fresh grooves.

### Workflow 3 — Live Drops, Effects & Full-Track Mixing
1. **Add Color & Drop Effects (`GRIT & PUNCH FX`)**: Blend in **Overdrive**, **Bitcrush**, **Phaser**, and **Pump**—plus momentary drop buttons (**Stutter**, **Tape Stop**, **Wash**, **Half-Time**) for build-ups and transitions.
2. **Switch Song Sections (`8 Scenes`)**: Store intros, verses, and drops in Scenes `S1–S8`, then jump cleanly between them while jamming.
3. **Balance & Audition (`3 · 8-BUS MIXER` & `6 DEMO SONGS`)**: Level every track in the mixer, solo or mute parts, and listen to all **6 Showcase Songs** (*Orchestra*, *Jazz Big-Band*, *March*, *Sacred & Winter Suite*, *Modern Hip-Hop*, and *Metal Trap Fusion*) in the browser or straight off the FM-1.

# FM-1 Stack Trace CFW (Custom Firmware + K250 Web Workstation)

> **Launch the Live Web UI:** [**Open FM-1 Stack Trace Unified Studio (Web UI + 240×240 Hardware LCD Mirror)**](https://jonludwig1234.github.io/fm1-stacktrace-cfw/) — runs directly in your browser with Web Audio synthesis, zero install required.  
> **Documentation & Tutorial:** [**Getting Started Guide & Complete User's Manual (`docs/MANUAL.md`)**](docs/MANUAL.md) · [**Complete Hardware Deep-Dive Tutorial Video (21m 07s, 1080p)**](demos/FM1_STACKTRACE_COMPLETE_TUTORIAL.mp4)

**Open-source Custom Firmware (`FM1_OFFICIAL_OPEN.fwsc` / `FM1_K250_STACKTRACE.fwsc`) for the M-VAVE FM-1 Groovebox / Synthesizer**, built on FM1 Open V14 with 4 new Q23 fixed-point DSP synthesis engines (`+ K250 Sampler`), a 128-step Pro Sequencer, Euclidean & 303 Acid generators, an 8-scene clip launcher, live Grit & Punch FX, a zero-flash-write sample slicer, MIDI CC Learn, 6 built-in MIDI-driven showcase demos, USB WebMIDI custom K250/user sample bank flashing, and a standalone K250 & multi-engine browser workstation.

> **Safety First:** Always back up your Projects, Samples, and DX7 Voice Banks via the [M-VAVE FM-1 Workbench](https://open.m-vave.com/fm1-workbench) before flashing any custom firmware. You can return to stock V15 at any time using the official Workbench.

---

## What's New in Stack Trace CFW

| Area | Features Added |
| :--- | :--- |
| **4 Extra Live DSP Engines** (`cfw_dsp.c`) | **VA Poly** (dual-DCO SuperSaw + resonant SVF), **TR-909** (punchy analog/PCM hybrid kit), **C64 SID** (6581 chiptune arpeggiator & pulse/tri), **Granular** (real-time stereo scatter cloud), alongside Stock DX7 / 808 / Sampler |
| **128-Step Pro Sequencer** (`cfw_seq.c`) | Bank A (`1–64`) & Bank B (`65–128`), per-step **Probability** (`12%–100%`), **Conditionals** (`1:2`, `2:2`, `1:4`, `4:4`, `FILL`, `!FILL`, `1ST`), **1×–4× Ratchets**, and stopped step-time chord capture |
| **Algorithmic Generators** | **Euclidean Rhythm** generator (pulses / steps / rotation) & **303 Acid Pattern** generator (root, scale lock, density, seed) |
| **8-Scene Clip Launcher** | Snapshot & launch 8 scenes storing mute masks, Bank A/B state, per-track engines, pattern lengths, and tempo |
| **Grit & Punch Live FX** | **Overdrive**, **Bitcrusher**, **4-Stage Phaser**, **Sidechain Pump**, plus **Punch FX** (`STUTTER`, `TAPE STOP`, `WASH HPF`, `HALF-TIME`, `BIT SCATTER`) and `FILL` hold |
| **Zero-Flash-Write Slicer** | Slice any of the 8 flash sample slots into 2, 4, or 8 pads with custom start/end % — **no flash wear** |
| **MIDI CC Learn & USB Audio** | Map external MIDI CCs to Cutoff, Reso, Decay, Morph, Drive, Crush, Phaser, Sidechain, Punch FX, Fill, and USB Monitor; live USB Audio RX/TX telemetry |
| **6 Built-In Showcase Demos** | **Beethoven Orchestra (56s)**, **Jazz Big-Band All-Star (112s)**, **Stars & Stripes March (87s)**, **K250 Sacred & Winter Suite (44s)**, **Modern Hip-Hop User-Sample Demo (44s)**, and **Metal Trap Fusion (45s)** — stored as compact 24-PPQN MIDI streams in Flash (zero embedded WAVs) |
| **Unified Web Workstation** | Standalone `FM1_Web_Workstation.html` (on GitHub Releases) with 23 curated Kurzweil K250/K2000 ROM instruments + 7 Starter/User Sampled Instruments (`U01–U07` + custom drag-and-drop), 7 live synth engines (`K250`, `DX7`, `VA`, `B303`, `D808`, `SID`, `GRAN`), 8-bus mixer, 32-slot / Multi-Sample Keygroup USB WebMIDI Flash Bank Manager (plus downloadable `.fm1bank` genre packs in [`demos/banks/`](demos/banks/)), and 240×240 LCD mirror (plus FM-1 Workbench sources in [`web/`](web/)) |

---

## Flashing Guide (M-VAVE FM-1 Hardware)

1. **Back Up Your Synth**
   - Connect your FM-1 via USB and open the [M-VAVE FM-1 Workbench](https://open.m-vave.com/fm1-workbench).
   - Export your **Projects**, **Sample Bank**, and **DX7 Voice Banks A–D**.
2. **Download & Verify the Firmware**
   - Download `FM1_K250_STACKTRACE.fwsc` and `SHA256SUMS.txt` from the [GitHub Releases](../../releases) page.
   - Verify the SHA-256 checksum (`sha256sum -c SHA256SUMS.txt`).
3. **Flash via Workbench**
   - Select **Firmware Update -> Local File** in the Workbench and choose `FM1_K250_STACKTRACE.fwsc`.
   - Keep the FM-1 powered on and USB connected until the reboot splash screen (`STACK TRACE PRESENTS // K250 SIMULATOR`) appears.
4. **Rolling Back to Stock**
   - Use the M-VAVE Workbench firmware restore option to flash official V14/V15 at any time, then restore your exported backups.

---

## Quick-Start Hardware Controls

- **CFW Engines & Sound Params:** On track view, select between `STOCK`, `VA POLY`, `TR-909`, `C64 SID`, and `GRANULAR`, and tweak the 4 Q23 engine parameters (`0–100`).
- **128-Step Sequencer (Bank A/B):** Toggle Bank A (`1–64`) / Bank B (`65–128`) and edit per-step **Prob**, **Cond**, and **Ratchet (1×–4×)**.
- **Demo Jukebox:** Open the **DEMO SONGS** bank (`preset_bank == 2`) from the preset/project browser to audition all 6 built-in MIDI showcase tracks directly on the hardware DSP.
- **Zero-Wear Slicer:** Select a flash sample slot (`0–7`), set `2 / 4 / 8` slices and Start/End %, then apply to map slices across pads without writing to Flash.

---

## Walkthrough Video & UI Screenshots

### Feature Walkthrough Video

https://github.com/jonludwig1234/fm1-stacktrace-cfw/releases/download/v1.0.0-stacktrace/FM1_K250_STACKTRACE_YOUTUBE_16x9.mp4

[![Watch the Full 5m 59s Walkthrough Video](screenshots/01_workstation_overview.png)](https://github.com/jonludwig1234/fm1-stacktrace-cfw/releases/download/v1.0.0-stacktrace/FM1_K250_STACKTRACE_YOUTUBE_16x9.mp4)

### Workstation & CFW Screenshots

| Unified Studio & 6 Demo Songs | 8-Bus Mixer & FX LCD Mirror |
| :---: | :---: |
| ![Workstation Overview](screenshots/01_workstation_overview.png) | ![8-Bus Stage Mixer](screenshots/03_8bus_stage_mixer.png) |
| **23 K250 ROM + 7 User Sample Presets & Keybed** | **128-Step Pro Sequencer** |
| ![21 Kurzweil K250 Presets Keybed](screenshots/02_k250_presets_keybed.png) | ![128-Step Sequencer](screenshots/04_128step_sequencer.png) |
| **7 Live Synth Engines Selector** | **Grit & Punch FX + Hardware Inspector** |
| ![DX7 VA SID Engines](screenshots/05_dx7_va_sid_engines.png) | ![Grit FX and Granular](screenshots/06_slicer_granular_fx.png) |

---

## Demo Songs & Walkthrough Videos

See the step-by-step [**Getting Started Guide & Complete User's Manual**](docs/MANUAL.md) alongside all 6 mastered demo WAVs in [`demos/`](demos/) on [`v1.2.0-stacktrace`](../../releases/tag/v1.2.0-stacktrace):

- [`demos/FM1_STACKTRACE_COMPLETE_TUTORIAL.mp4`](demos/FM1_STACKTRACE_COMPLETE_TUTORIAL.mp4) — 21m 07s 1080p Complete Hardware Deep-Dive Masterclass (10 modules with live synchronized DSP/sample demonstrations covering M-VAVE FM-1 tour, backup/flash/rollback, panel shortcuts, all 7 synth engines, 8-bar sequencer & Euclidean/Acid generators, sample slicer, FX/Drop FX/MIDI Learn, Scenes/Demos, USB sample flashing & 5-minute jam recipe)
- [`demos/FM1_K250_STACKTRACE_YOUTUBE_16x9.mp4`](demos/FM1_K250_STACKTRACE_YOUTUBE_16x9.mp4) — 5m 59s 16:9 feature walkthrough
- [`demos/FM1_K250_STACKTRACE_SHORT_9x16.mp4`](demos/FM1_K250_STACKTRACE_SHORT_9x16.mp4) — 56s 9:16 vertical showcase
- [`demos/FM1_K250_SONG1_ORCHESTRA_56s.wav`](demos/FM1_K250_SONG1_ORCHESTRA_56s.wav) — Beethoven Concerto No. 3 Orchestra (56s)
- [`demos/FM1_K250_SONG2_JAZZ_112s.wav`](demos/FM1_K250_SONG2_JAZZ_112s.wav) — Jazz Big-Band All-Star (112s)
- [`demos/FM1_K250_SONG3_MARCH_87s.wav`](demos/FM1_K250_SONG3_MARCH_87s.wav) — Stars & Stripes Forever March (87s)
- [`demos/FM1_K250_SONG4_SUITE_44s.wav`](demos/FM1_K250_SONG4_SUITE_44s.wav) — K250 Sacred Pipe Organ & Winter Solstice Piano/Strings Suite (44s)
- [`demos/FM1_K250_SONG5_HIPHOP_44s.wav`](demos/FM1_K250_SONG5_HIPHOP_44s.wav) — Modern Hip-Hop Instrumental powered by [`demos/user_hiphop_samples/`](demos/user_hiphop_samples/) User-Supplied WAV Samples (44s)
- [`demos/FM1_K250_SONG6_METAL_TRAP_45s.wav`](demos/FM1_K250_SONG6_METAL_TRAP_45s.wav) — Heavy Metal Trap Fusion combining palm-muted djent/overdriven guitars, gliding 808 sub-bass, Sonor double-kicks, TR-808 hat ratchets, DX7 bells & gothic choir (45s)

---

## Standalone Web Workstation & K250 / User Sample Bank Controller

Download `FM1_Web_Workstation.html` from [GitHub Releases](../../releases/latest) and open it directly in any modern Chromium/Firefox/Safari browser (self-contained offline HTML, no local server required), or bundle a fresh standalone build via `python3 tools/build_standalone_web.py`:
- **User-Supplied Sampled Instruments (`⬆ USER SAMPLES`)**: Import or drag-and-drop your own `.wav`, `.mp3`, `.ogg`, `.flac`, or `.aif` audio files cleanly into the Preset Browser (`USER` category), configure root MIDI pitch and `Loop` / `1-Shot` / `Drum` mode, swap starter slots (`U01–U07`) live while Demo 5 plays, play chromatically on the keybed/sequencer, and push custom instruments directly into the FM-1 hardware Flash Bank.
- **Hardware K250 Bank Manager (`⚡ FM-1 K250 BANK`)**: Pick up to **32 Kurzweil K250 ROM or User-Supplied sample slots** (`v2` bank inside the `436 KiB` flash partition — enough for all 23 K250 + 7 starter User instruments at once via **All 30 Studio**, plus **Multi-Sample Keygroups** via **`＋ Keygroup (3×)`** splitting instruments cleanly across Low/Mid/High keyboard zones) or load curated downloadable packs in [`demos/banks/`](demos/banks/) (`complete_30in1_studio.fm1bank`, `cinema_keygroups.fm1bank`, `jazz_combo_keygroups.fm1bank`, `rock_metal_keygroups.fm1bank`, `hiphop_crate_keygroups.fm1bank`) and flash over **USB WebMIDI SysEx** (`cmd 12/13/14`) — driving the firmware's polyphonic chromatic **`K250 SAMPLER`** engine (`app/cfw_dsp.c`).
- Audition all **23 curated Kurzweil K250/K2000 ROM instruments** + **User Sampled Instruments** alongside **7 live synth engines** (`K250`, `DX7`, `VA`, `B303`, `D808`, `SID`, `GRAN`).
- Play all **6 Showcase Demo Songs** live across the 8-bus studio mixer with per-track macros, 128-step sequencer, and live Grit & Punch FX.
- Preview the live **240×240 Hardware LCD Mirror** synchronously across `HOME`, `SEQ`, `FX`, and `EDIT` views.

---

## Building from Source

Firmware builds target the **AC791N (PI32v2 `r3`)** using the JieLi 2.5.3 toolchain (`clang.exe`, `pi32v2-ld.exe`, `llvm-objcopy.exe`).

- Windows PowerShell (official SDK flow):
  ```powershell
  $env:FM1_PI32_TOOLCHAIN = 'C:\JL\pi32'
  .\sdk\Build.ps1 -FirmwareOnly -Toolchain 'C:\JL\pi32'
  ```
- Linux (via Wine + Python packager; set `FM1_PI32_TOOLCHAIN` to your JieLi PI32v2 directory):
  1. Generate compact Flash assets (`cfw_demo_songs.h`, `stacktrace_avatar_rle.h`): `python3 tools/gen_firmware_assets.py`
  2. Compile & link `sdk.elf`: `FM1_PI32_TOOLCHAIN=/path/to/jieli_pi32 python3 tools/build_firmware.py`
  3. Package `FM1_OFFICIAL_OPEN.fwsc`: `FM1_PI32_TOOLCHAIN=/path/to/jieli_pi32 python3 tools/package_fw.py`
  4. Verify ELF/ISR/Container integrity (`7/7 PASS`): `FM1_PI32_TOOLCHAIN=/path/to/jieli_pi32 python3 tools/verify_firmware_suite.py`
- Host-side storage fault-injection & unit tests (Linux/macOS with `gcc`):
  ```bash
  gcc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Iapp -Iapp/synth -Isdk/include tests/test_storage_faults.c app/project.c app/fm_library.c -o /tmp/test_storage_faults && /tmp/test_storage_faults
  gcc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Iapp -Iapp/synth -Isdk/include tests/test_cfw_fixes.c app/presets.c app/samples.c -o /tmp/test_cfw_fixes && /tmp/test_cfw_fixes
  ```

---

## License & Attribution

- **Application Firmware (`app/`):** [GPLv3 with the FM1 SDK linking exception](LICENSE.md).
- **Device Engine SDK (`sdk/`):** Binary SDK provided under separate terms; retain [THIRD_PARTY.md](THIRD_PARTY.md) when distributing builds.
- Built on [m-vave/fm1_open](https://github.com/m-vave/fm1_open).

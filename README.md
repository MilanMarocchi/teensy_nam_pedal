# Teensy 4.1 NAM A2-Lite Amp Modeller

Firmware plus native Dear ImGui and browser editors for a Teensy 4.1 running lightweight Neural Amp Modeler captures on a Blackaddr/TGA Pro MKII-style WM8731 audio board.

This repo currently targets a practical pedal build rather than a generic NAM host. The firmware uses the Teensy Audio Library and BALibrary for the Blackaddr codec/control hardware, then runs an embedded A2-Lite `WaveNet` engine extracted from TONE3000's `nam-pedal` reference. A2-Lite was called A2-Nano before its official release.

The combined firmware source is published under GPL-3.0-or-later because it statically integrates BALibrary in a microcontroller firmware image. See [Third-Party Licenses and Notices](THIRD_PARTY_LICENSES.md) for the BALibrary LGPL/GPL details and the MIT-licensed NAM components.

## Current State

- Working real-time audio path on Teensy 4.1.
- Embedded NAM slots:
  - `fender_deluxe_klon`
  - `rectifier_red_ts9`
- USB serial protocol for the browser GUI and tests.
- Browser GUI in `gui/index.html` using Web Serial.
- Standalone C++ Dear ImGui controller in `desktop/` using SDL2 and native serial I/O.
- Three hardware pots mapped to gain, tone, and output.
- Two hardware switches mapped to previous/next amp.
- SD loading support for raw A2-Lite `.a2n` weight files.
- Adjustable drive, presence, and output ranges shared by the editors and physical pots.

The firmware is intentionally limited to the small 1,871-weight A2-Lite `WaveNet` format used by the current embedded engine. Full `.nam` and `.namb` files are not loaded directly on the pedal yet.

## Hardware

- Teensy 4.1.
- Blackaddr/TGA Pro MKII-style audio board with WM8731 codec.
- Blackaddr expansion controls: 3 pots, 2 switches, 2 LEDs.
- Guitar into the board audio input.
- Board audio output into an audio interface, amp input, powered speaker, or headphones amp.

See [Hardware Notes](docs/HARDWARE.md) for jack routing, power notes, and control mapping.

## Quick Start

Install PlatformIO, clone with submodules, then build the NAM firmware:

```sh
git clone --recurse-submodules <your-repo-url>
cd amp_modeller
pio run -e teensy41_nam
pio run -e teensy41_nam -t upload
pio device monitor -b 115200
```

Expected serial state after boot:

```text
STATE ... bypass=0 model=1 modelIndex=0 modelName=fender_deluxe_klon ... cpu=38...
```

If `model=1` and `bypass=0`, NAM is active. If the sound is too dirty, turn down pot 1/gain. If it is too quiet, turn up pot 3/output.

## Controls

Hardware controls:

- Pot 1: gain/drive, `0.35` to `3.00`.
- Pot 2: tone/presence, `-0.65` to `+0.65`.
- Pot 3: output level, `0.20` to `1.50`.
- Switch 1: previous embedded amp.
- Switch 2: next embedded amp.
- LED 1/2: embedded amp slot indicator.

Serial/Web GUI commands:

```text
SET drive 0.700
SET output 0.850
SET bypass 0
SET test 1
RANGE drive 0.35 3.0
RANGE presence -0.65 0.65
RANGE output 0.2 1.5
CHAIN lowcut drive amp output
MODEL fender
MODEL rectifier
MODEL next
MODEL prev
LOAD /model.a2n
LIST
GET
```

## Browser GUI

Open [gui/index.html](gui/index.html) in Chrome or Edge and click `Connect`.

The GUI talks to the Teensy over Web Serial. It can edit drive, output, gate, low cut, presence, chain order, bypass, test tone, and model reload commands.

## Standalone Desktop App

Install SDL2, then build the native Dear ImGui controller. CMake fetches a pinned Dear ImGui release on the first configure:

```sh
./tools/build_desktop.sh
./desktop/build/amp_modeller_desktop
```

The app currently targets macOS and Linux serial devices. It supports embedded and SD models, live meters, signal-chain editing, presets, and physical control ranges.

## Models

The currently embedded model headers are generated from TONE3000 A2 captures:

- Fender Deluxe/Klon A2-Lite weights in `src/fender_deluxe_weights.h`.
- Rectifier Red + TS9 A2-Lite weights in `src/rectifier_red_ts9_weights.h`.

Small raw SD-card weight files are also included:

- `models/fender_deluxe_klon.a2n`
- `models/rectifier_red_ts9.a2n`

Validate and extract a downloaded A2 container with `tools/a2lite_extract.py`. See [Model Notes](docs/MODELS.md) for the exact commands, licensing, and a starter shortlist across clean, crunch, high-gain, and bass ranges.

## Tests

Build the native serial/audio test:

```sh
./tools/build_hw_tests.sh
```

Run against a connected Teensy:

```sh
build/tests/hw_audio_test --serial /dev/cu.usbmodemXXXX
```

Run the GUI smoke test:

```sh
./tools/test_gui.sh
python3 -m unittest tests/test_a2lite_extract.py
```

For interface audio capture testing, see [Development Notes](docs/DEVELOPMENT.md).

## Publishing

Before making the repository public, read [GitHub Publishing Notes](docs/GITHUB.md). The key points are to push submodule metadata, keep the GPL license and third-party notices, and mention that full `.nam` model containers are intentionally ignored.

## License

The combined firmware source is licensed under [GPL-3.0-or-later](LICENSE).

Third-party code is kept in Git submodules and remains under its own upstream license:

- `external/BALibrary`
- `external/nam-pedal`

See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for details. Model captures and generated model-weight assets may have their own source terms. Check the source model page before redistributing additional models.

## Repository Layout

- `src/`: Teensy firmware.
- `gui/`: browser editor.
- `desktop/`: standalone C++ Dear ImGui editor.
- `models/`: small SD-ready raw A2-Lite model files.
- `tests/`: GUI and hardware test programs.
- `tools/`: local helper scripts.
- `external/BALibrary`: Blackaddr hardware support submodule.
- `external/nam-pedal`: TONE3000 embedded NAM reference submodule.

## Known Limits

- Only the 1,871-weight A2-Lite `WaveNet` layout is supported by the embedded C engine.
- Full `.nam` JSON containers are not parsed on-device.
- `.namb` loading is not wired into the real-time firmware yet.
- Cab/IR is currently a simple placeholder filter/blend, not a full convolution IR loader.
- The Fender slot is a Fender Deluxe/Klon capture, not a pristine clean Deluxe Reverb capture.

## References

- TONE3000 NAM pedal reference: https://github.com/tone-3000/nam-pedal
- Blackaddr BALibrary: https://github.com/Blackaddr/BALibrary
- PlatformIO Teensy docs: https://docs.platformio.org/page/boards/teensy/teensy41.html

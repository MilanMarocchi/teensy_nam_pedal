# Teensy 4.1 NAM A2-Lite Amp Modeller

Firmware and browser GUI for a Teensy 4.1 with a Blackaddr/TGA Pro-style SGTL5000 guitar audio board.

The firmware uses the Teensy Audio Library for I2S audio and includes the official TONE3000 embedded NAM reference in `external/nam-pedal`.

Current default build is a stable GUI-controlled passthrough/preamp shell with drive, output, gate, low cut, presence, bypass, and serial/Web Serial control. The upstream NAM A2-lite loader and converter are fetched and wired as source material, but the full firmware NAM engine is disabled by default because the upstream C++ exception-heavy loader currently exceeds Teensy/PlatformIO linker constraints without a no-exceptions embedded port.

## Hardware Assumptions

- Teensy 4.1.
- Blackaddr Audio guitar board using the Teensy Audio Library SGTL5000/I2S path.
- Guitar is connected to the board input. Output goes to amp, audio interface, headphones amp, or FRFR.
- SD card is FAT32 formatted and inserted in the Teensy 4.1 SD slot.

## Build Firmware

```sh
pio run
pio run -t upload
pio device monitor -b 115200
```

## Hardware Audio Test

Build the native hardware test:

```sh
./tools/build_hw_tests.sh
```

Run the serial/DSP meter test against the connected Teensy:

```sh
build/tests/hw_audio_test --serial /dev/cu.usbmodemXXXX
```

This test sends `GET`, applies the default FX chain, enables the firmware test tone, and passes only if the Teensy reports a nonzero output meter. It proves the USB control path and firmware DSP path are alive. It does not prove that the analog jack or interface routing is correct.

To also capture audio from the interface, connect the pedal `Audio Output` to your interface input, make that input available to macOS/ffmpeg, then run:

```sh
ffmpeg -f avfoundation -list_devices true -i ""
AUDIO_DEVICE_INDEX=":5" AUDIO_CHANNEL=c0 ./tools/capture_audio_test.sh
```

Change `AUDIO_DEVICE_INDEX` to the ffmpeg audio device shown for your interface. For multi-input interfaces, change `AUDIO_CHANNEL` to the input channel ffmpeg exposes for the jack you are using, for example `c0`, `c1`, or `c2`. The capture test records the firmware 440 Hz test tone and fails if the WAV is too quiet or does not look like the expected tone.

## Prepare A2-Lite Model

A2 models are distributed as `.nam`. Embedded use should convert them to `.namb`.

```sh
./tools/build_nam_tools.sh
external/nam-pedal/nam-binary-loader/build/nam2namb path/to/model.nam models/model.namb
```

Copy `models/model.namb` to the SD card root as `model.namb` once the firmware NAM engine is enabled.

Use A2-Lite capable models from TONE3000. Current NAM A2 guidance says a single A2 model can run as A2-Full or A2-Lite, and embedded products should use the `.namb` binary format.

## GUI

Open `gui/index.html` in Chrome or Edge and click `Connect`. It uses Web Serial over the Teensy's USB serial port.

Controls:

- Bypass
- Input drive
- Output level
- Gate threshold
- Low cut
- Presence
- Cab IR blend placeholder
- Model reload

Hardware controls on the Blackaddr expansion:

- Pot 1: gain/drive, mapped from 0.35 to 3.00 so the Fender/Klon slot can clean up
- Pot 2: tone/presence
- Pot 3: output level, mapped from 0.20 to 1.50 for enough level from lower-output amp captures
- Switch 1: previous amp model
- Switch 2: next amp model
- LED 1/2: current embedded amp slot indicator

The current default firmware implements gain, output, low cut, presence, gate, bypass, and model reload command handling. Cab IR blend is in the protocol and GUI as a placeholder for the next DSP block.

## NAM Engine Status

`external/nam-pedal` is fetched and `src/nam_external.cpp` contains the first Teensy aggregate integration attempt. The default PlatformIO environment excludes it with `NAM_ENGINE_DISABLED` so the hardware shell builds and runs now. Re-enabling it needs a no-exceptions `.namb` loader/factory or a Teensy linker strategy that supports the upstream C++ exception runtime without pulling libstdc++ locale/iostream machinery into invalid ARM unwind placements.

## Serial Protocol

The GUI sends one-line commands:

```text
SET drive 1.250
SET output 0.800
SET bypass 0
SET test 1
CHAIN gate lowcut drive amp cab presence output
MODEL fender
MODEL rectifier
MODEL next
MODEL prev
LOAD
GET
```

The firmware prints state as JSON-like lines:

```text
STATE drive=1.000 output=0.800 gate=-70.0 lowcut=80.0 presence=0.00 cab=0.00 bypass=0 model=1 cpu=42.1 max=55.3
```

## References

- TONE3000 A2 guide: https://www.tone3000.com/guides/nam-a2-the-complete-guide
- Embedded reference: https://github.com/tone-3000/nam-pedal
- `.namb` loader: https://github.com/tone-3000/nam-binary-loader

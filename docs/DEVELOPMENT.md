# Development Notes

## PlatformIO Environments

Build the working NAM firmware:

```sh
pio run -e teensy41_nam
```

Flash:

```sh
pio run -e teensy41_nam -t upload
```

Monitor:

```sh
pio device monitor -b 115200
```

The plain `teensy41` environment builds with `NAM_ENGINE_DISABLED`; use `teensy41_nam` for the actual amp model firmware.

## GUI Test

```sh
./tools/test_gui.sh
python3 -m unittest tests/test_a2lite_extract.py
```

This is a lightweight Node smoke test for the browser editor JavaScript.

## Desktop App

```sh
./tools/build_desktop.sh
./desktop/build/amp_modeller_desktop
```

The first configure downloads the pinned Dear ImGui source. SDL2 must be installed through the host package manager.

## Hardware Serial Test

```sh
./tools/build_hw_tests.sh
build/tests/hw_audio_test --serial /dev/cu.usbmodemXXXX
```

The test sends serial commands, enables the firmware test tone, and checks the firmware output meter. It verifies firmware control and DSP state, not the analog interface wiring.

## Audio Capture Test

List macOS audio devices:

```sh
ffmpeg -f avfoundation -list_devices true -i ""
```

Run capture test:

```sh
AUDIO_DEVICE_INDEX=":5" AUDIO_CHANNEL=c0 ./tools/capture_audio_test.sh
```

Adjust `AUDIO_DEVICE_INDEX` and `AUDIO_CHANNEL` for your interface input.

The firmware and WM8731 are configured for 48 kHz to match the A2 model. Confirm the captured interface file reports 48 kHz during board validation.

## Submodules

Clone with:

```sh
git clone --recurse-submodules <repo-url>
```

If already cloned:

```sh
git submodule update --init --recursive
```

Submodules:

- `external/BALibrary`
- `external/nam-pedal`

`external/nam-pedal` may contain its own nested `nam-binary-loader` checkout locally. The root repo ignores untracked nested submodule noise for that path.

## License

The combined firmware source is GPL-3.0-or-later. Submodules and model assets retain their own upstream licenses and terms. See `THIRD_PARTY_LICENSES.md`.

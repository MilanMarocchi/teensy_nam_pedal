# Hardware Notes

## Target Board

This firmware is configured for:

- Teensy 4.1.
- Blackaddr/TGA Pro MKII-style WM8731 audio board.
- Blackaddr expansion board controls.

The firmware calls `TGA_PRO_MKII_REV1(0)` from BALibrary, then uses these BALibrary-provided expansion pins:

- `BA_EXPAND_POT1_PIN`
- `BA_EXPAND_POT2_PIN`
- `BA_EXPAND_POT3_PIN`
- `BA_EXPAND_SW1_PIN`
- `BA_EXPAND_SW2_PIN`
- `BA_EXPAND_LED1_PIN`
- `BA_EXPAND_LED2_PIN`

The two switch pins are forced to `INPUT_PULLUP` after registration to avoid accidental model switching from floating inputs.

## Jacks

Use the Blackaddr board audio input for guitar and the audio output for the pedal output. The Teensy USB connection is only for power, flashing, and serial control; it is not the guitar audio path.

For testing into an audio interface:

1. Guitar into the Blackaddr audio input.
2. Blackaddr audio output into an interface instrument/line input.
3. Keep the interface gain conservative at first.
4. Use the pedal output pot to set level.

## Power

The Teensy can be powered over micro USB for development. If your enclosure/pedal board has a 9 V supply section, verify its wiring against the Blackaddr board documentation before applying pedalboard power. Do not assume every Blackaddr revision exposes a clearly labelled 9 V point in the same place.

## Control Mapping

- Pot 1: gain/drive, `0.35` to `3.00`.
- Pot 2: tone/presence, `-0.65` to `+0.65`.
- Pot 3: output, `0.20` to `1.50`.
- Switch 1: previous model.
- Switch 2: next model.
- LED 1: Fender slot.
- LED 2: Rectifier slot.

The pot ranges are runtime defaults. Use `RANGE drive`, `RANGE presence`, and `RANGE output` from either editor to narrow or shift their sweeps for a particular capture.

## Sample Rate

The A2 model and Teensy I2S clock run at 48 kHz. Firmware setup overrides BALibrary's WM8731 sampling register default to select 48 kHz with a 256 x Fs master clock. Confirm codec lock and a 48 kHz captured stream during the first board bring-up.

## Serial Sanity Check

Run:

```sh
pio device monitor -b 115200
```

A healthy NAM boot looks like:

```text
STATE ... bypass=0 model=1 modelIndex=0 modelName=fender_deluxe_klon ... cpu=38...
```

Important fields:

- `bypass=0`: DSP chain is active.
- `model=1`: NAM model is loaded.
- `modelName=...`: current amp slot.
- `in=...`: guitar/input meter.
- `out=...`: output meter.
- `cpu=...`: audio processing load.

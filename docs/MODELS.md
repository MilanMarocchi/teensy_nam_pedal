# Model Notes

## Supported Runtime Format

The firmware currently supports one small model layout:

- NAM A2-Lite `WaveNet` (called A2-Nano before release)
- 1,871 float weights
- Raw little-endian `float32` SD file size: `7,484` bytes

These raw files use the local `.a2n` extension. They are not official NAM container files; they are firmware-specific raw weight blobs. The extractor validates the exact layer topology as well as the weight count because matching the file size alone is not sufficient.

Included SD-ready files:

- `models/fender_deluxe_klon.a2n`
- `models/rectifier_red_ts9.a2n`

## Embedded Slots

The firmware also embeds two model headers:

- `src/fender_deluxe_weights.h`
- `src/rectifier_red_ts9_weights.h`

Embedded model slots are selected with:

```text
MODEL fender
MODEL rectifier
MODEL next
MODEL prev
```

## SD Loading

If a FAT32 SD card is inserted in the Teensy 4.1 SD slot, the firmware can load raw `.a2n` files:

```text
LOAD /model.a2n
LOAD /fender_deluxe_klon.a2n
LOAD /rectifier_red_ts9.a2n
LIST
```

If the SD file is missing, the firmware falls back to the current embedded slot.

## Preparing A2 Models

Download the `.nam` file from its authorized source, then run:

```sh
python3 tools/a2lite_extract.py --check ~/Downloads/capture.nam
python3 tools/a2lite_extract.py ~/Downloads/capture.nam -o models/capture.a2n \
  --manifest models/capture.manifest.json
```

Copy the resulting `.a2n` files to the root of a FAT32 SD card. The firmware `LIST` command and both editors can enumerate them. Keep the manifest with your local model library for provenance; it does not grant redistribution rights.

## Starter Validation Set

Use full-rig captures first because this firmware does not yet have a real convolution IR loader. TONE3000's [Full Rig Run Down](https://www.tone3000.com/tones/full-rig-run-down-62048) explicitly provides both A2 tiers for six useful reference tones:

| Range | Suggested capture | Purpose |
| --- | --- | --- |
| Clean | Fender Princeton clean EOB, 1x10, SM57 | Clean headroom and transient baseline |
| Edge/crunch | Blackstar TV10, 1x10, SM57 | Mid-gain breakup |
| High gain | Mesa Boogie Dual Rectifier, SM57, gain 10 | Loose modern high gain |
| Tight high gain | EVH 5150 Red + Maxon OD808 | Boosted rhythm and gate tuning |
| Lead | EVH 5150 Red, SM57, gain 10 | Saturated lead reference |
| Bass | Ampeg Fliptop B18, 1x18, SM57 | Low-frequency behavior |

This is a coverage-oriented shortlist, not an objective ranking. Audition each A2-Lite tier against its preview and compare reported ESR where available. Start with `cab=0` for full-rig captures because the cabinet and microphone are already part of the model.

## What Does Not Work Yet

These are not loaded directly on the pedal yet:

- Full `.nam` JSON model containers.
- `.namb` binary model containers.
- A2-Full submodels.
- Arbitrary NAM architectures.

To add another amp today, extract the 1,871-weight A2-Lite `WaveNet` submodel and generate either:

- a `src/*_weights.h` embedded header, or
- a raw `.a2n` float32 file.

## Current Tone Caveat

The Fender slot is a Fender Deluxe/Klon capture. It can be cleaner at lower drive settings, but it is not a pristine clean Deluxe Reverb model. A better clean slot should use a compatible clean A2-Lite capture.

## License Notes

The combined firmware source is GPL-3.0-or-later. Model captures and generated model-weight assets may have their own source terms. TONE3000's T3K license permits using the data file and publishing audio output, but does not permit republishing the model data without the author's permission. Check every source page before committing or distributing `.nam` or derived `.a2n` files.

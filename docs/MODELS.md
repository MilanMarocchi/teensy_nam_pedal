# Model Notes

## Supported Runtime Format

The firmware currently supports one small model layout:

- NAM A2-nano `WaveNet`
- 1,871 float weights
- Raw little-endian `float32` SD file size: `7,484` bytes

These raw files use the local `.a2n` extension. They are not official NAM container files; they are firmware-specific raw weight blobs.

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
```

If the SD file is missing, the firmware falls back to the current embedded slot.

## What Does Not Work Yet

These are not loaded directly on the pedal yet:

- Full `.nam` JSON model containers.
- `.namb` binary model containers.
- Larger A2 submodels.
- Arbitrary NAM architectures.

To add another amp today, extract the 1,871-weight A2-nano `WaveNet` submodel and generate either:

- a `src/*_weights.h` embedded header, or
- a raw `.a2n` float32 file.

## Current Tone Caveat

The Fender slot is a Fender Deluxe/Klon capture. It can be cleaner at lower drive settings, but it is not a pristine clean Deluxe Reverb model. A better clean slot should use a compatible clean A2-nano capture.

## License Notes

The firmware code in this repository is MIT licensed. Model captures and generated model-weight assets may have their own source terms. Check the source page for any additional model before committing or redistributing it.

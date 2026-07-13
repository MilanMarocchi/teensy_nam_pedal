# Board Validation Handoff

Local builds and protocol tests cannot verify codec clocking, analog levels, real-time deadline margin, or subjective model quality. Run these checks in order when the board is available.

## Validation Run: 2026-07-13

Completed on Teensy serial device `/dev/cu.usbmodem102814401`:

- Production `teensy41_nam` firmware flashed successfully through the HalfKay bootloader.
- Fender and Rectifier embedded models both loaded and switched successfully.
- Internal 440 Hz test tone traversed the active NAM chain; metered input reached `0.103` and output `0.051` in the final run with the physical controls near minimum.
- Runtime CPU was approximately `42.3%`, with `43.5%` observed maximum.
- Signal-chain and physical drive-range commands round-tripped successfully.
- SD initialized and listed successfully, but reported `MODELS count=0`.
- Final state: Fender model, bypass off, test tone off, default drive range restored.

Still outstanding:

- A Clarett 8PreX was attached and all 28 DAW input channels were scanned. Channel 1 showed only its noise floor and no continuous 440 Hz tone. A temporary 44.1 kHz firmware A/B test produced the same result, ruling out the firmware's 48 kHz selection as the cause. Verify the Blackaddr output jack/cable and Clarett DAW-input routing before repeating analog measurements.
- The SD card needs compatible `.a2n` files copied to its root before load testing.
- Switch debounce, LEDs, and full physical pot travel need observation on the hardware.

## Bring-Up

1. Flash `teensy41_nam` and capture the complete boot log.
2. Confirm `BOOT sd=1`, `model=1`, `bypass=0`, and a sensible `modelName`.
3. Confirm the interface or recorder sees a 48 kHz stream. Silence or pitch/time errors indicate a WM8731 clock/register problem.
4. Run `build/tests/hw_audio_test --serial <port>` with the internal test tone.
5. Capture ten seconds of test tone and verify approximately 440 Hz, stable level, no dropouts, and no DC offset.

## Real-Time Audio

1. Record bypass, embedded Fender, and embedded Rectifier passes with the same reamped DI.
2. Record CPU and maximum CPU values for at least one minute per model.
3. Treat sustained CPU above 80 percent or any audio memory allocation failure as a release blocker.
4. Switch models repeatedly while monitoring for hangs, bursts, stale names, and excessive mute time.
5. Load valid, wrong-size, truncated, and non-finite `.a2n` files; invalid files must fail without replacing the active model.

## Controls And SD

1. Sweep every pot end to end using both default and narrowed `RANGE` settings.
2. Confirm switches move between embedded models once per press and LEDs match the selected slot.
3. Run `LIST` with no card, an empty FAT32 card, and a card containing several `.a2n` files.
4. Confirm both desktop and web editors parse live state, apply a rig, edit physical ranges, and load an SD path.

## Model Evaluation

Use one fixed DI and loudness-match the outputs before judging tone. For full-rig captures set `cab=0`; for amp-only captures defer evaluation until a real IR convolution stage exists. Keep the original `.nam`, source URL/license, extractor manifest, reamped WAV, and notes together for each candidate.

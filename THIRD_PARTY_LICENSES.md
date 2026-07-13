# Third-Party Licenses and Notices

This file summarizes the main third-party licensing inputs for this repository. It is not legal advice.

## Project License Choice

The combined firmware in this repository is licensed as GPL-3.0-or-later.

Reason: the firmware integrates BALibrary directly into a statically linked Teensy firmware image and includes BALibrary C++ headers/macros in project code. BALibrary's root `LICENSE` file is GNU LGPL-2.1 text, but the checked-out BALibrary source headers also contain GNU GPL v3-or-later notices. GPL-3.0-or-later is therefore the conservative license choice for publishing the combined firmware source.

## BALibrary

- Path: `external/BALibrary`
- Upstream: https://github.com/Blackaddr/BALibrary
- Root license file in this checkout: GNU LGPL-2.1
- Source header notices in this checkout: GNU GPL v3-or-later
- Copyright holder shown in source: Blackaddr Audio / Steve Lascos

Because the firmware is statically linked for a microcontroller, redistributors should provide source sufficient for users to rebuild and relink the firmware with modified library sources.

## TONE3000 nam-pedal

- Path: `external/nam-pedal`
- Upstream: https://github.com/tone-3000/nam-pedal
- License in this checkout: MIT
- Copyright notice in license: Copyright (c) 2026 TONE3000

## NeuralAmpModelerCore

- Path: `external/nam-pedal/NeuralAmpModelerCore`
- License in this checkout: MIT
- Copyright notice in license: Copyright (c) 2023-2025 Steven Atkinson

## nam-binary-loader

- Path: `external/nam-pedal/nam-binary-loader`
- License in this checkout: MIT
- Copyright notice in license: Copyright (c) 2026 Joao Felipe Santos

## Dear ImGui

- Build source: fetched by `desktop/CMakeLists.txt` from https://github.com/ocornut/imgui
- Pinned version: `v1.91.9b`
- License: MIT
- Copyright notice: Copyright (c) 2014-2025 Omar Cornut

## SDL2

The standalone controller links to the system SDL2 installation. SDL2 retains its upstream zlib license and is not vendored in this repository.

## Teensy / PlatformIO / Arduino Dependencies

The firmware is built with PlatformIO's Teensy platform and the Arduino/Teensy framework packages. Those dependencies retain their own upstream licenses and notices.

## Model Assets

The included `.a2n` files and embedded weight headers are derived from TONE3000 model files used during development. Model captures may have their own source terms separate from this repository's source-code license. Check the source model page before redistributing additional model captures or generated weights.

## Hardware Files

This repository does not redistribute Blackaddr/TGA Pro PCB design files. Public schematics and integration documentation from hardware vendors remain under their own terms.

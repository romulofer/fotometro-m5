# AGENTS.md — Fotômetro M5

Guide for AI coding agents working on this repository. `CLAUDE.md` (Portuguese) is the detailed source; `docs/spec.md` and `docs/plan.md` describe behavior and roadmap. Keep this file in sync when rules change.

## Project

Incident-light meter for film photography: **M5StickC Plus** (ESP32-PICO-D4) + **BH1750** (GY-302 module) on I²C, address 0x23. Current wiring: GY-302 on a home-made board on the HAT header, SDA G26, SCL G0 (G0 is a strapping pin: SCL only; the module's 4.7 kΩ pull-ups keep it high), ADDR to GND, powered from 3V3. The firmware auto-detects the pins at boot and after a failed measurement: HAT G26/G0, official Hat DLight G0/G26, Grove G32/G33 (`config::kI2cCandidates`, order logic in `lib/bh1750/pin_detect.h`).

- The user fixes two of ISO / aperture / shutter; the meter computes the third.
- Diffuser setting: flat (C = 250) or dome (C ≈ 330), each with its own calibration offset.
- `EV100 = log2(lux · 100 / C)`; results rounded to 1/3-stop scales with OVER/UNDER flags.
- No flash metering, no reflected/spot metering.

## Layout

```
src/main.cpp     hardware glue: setup/loop, feeds lib/app, draws via lib/ui
lib/config/      config.h (pins, constants, limits), theme.h (colors)
lib/exposure/    EV math, scales, solve()            — pure C++, no Arduino
lib/bh1750/      raw→lux, auto-range (pure) + I²C driver over II2cBus
lib/settings/    Settings defaults/validation (pure) + NVS store
lib/power/       inactivity timer, battery smoothing (pure) + sleep/brightness
lib/app/         UI state machine                     — pure C++
lib/ui/          screen drawing (M5Unified)
lib/i18n/        screen language (English default, Portuguese); every text written in both with i18n::tr(), ASCII only
lib/donate/      Pix BR Code payload + CRC16          — pure C++
test/            Unity tests (native) and test_device_* (on target)
hardware/placa-sensor/  KiCad 10 project of the sensor carrier PCB; fabrication files in fab/ (CC BY 4.0)
hardware/case/   3D-print parts (GY-302 dome, cold-shoe stand): parametric FreeCAD script (MIT) + STL/3MF/STEP (CC BY 4.0)
e2e/             pytest + pyserial against firmware built with test hooks
```

## Commands

PlatformIO lives at `~/.platformio/penv/bin/pio` if `pio` is not on PATH.

| Action | Command |
|---|---|
| Build | `pio run -e m5stickc-plus` |
| Flash | `pio run -e m5stickc-plus -t upload` |
| Serial monitor | `pio device monitor` |
| Host unit tests | `pio test -e native` |
| On-device tests | `pio test -e m5stickc-plus` |
| E2E | `pio run -e m5stickc-plus-e2e -t upload && FOTOMETRO_PORT=/dev/ttyUSB0 pytest e2e/` |
| Static analysis | `pio check` |
| Release image | `scripts/release.sh` (`scripts/` is local only, not in git) (merged `dist/fotometro-m5-vX.Y.Z.bin` for 0x0; `--flash` writes it to the Stick) |
| Docs (PDFs, README screens) | `python scripts/make_docs.py docs` (needs reportlab), `python scripts/build_assembly_guide.py` (needs Chrome) |

E2E tests reset the device settings to defaults (`reset-settings`); reflash the normal build afterwards.

A change is done only when build, native tests and `pio check` pass; with the device connected, also on-device and E2E tests.

## Code and test rules

- Hardware-independent logic goes into pure functions in `lib/` and has native tests. `lib/exposure`, `lib/app` and `lib/donate` must not include `Arduino.h` or M5Unified.
- Hardware access (I²C, NVS, display, buttons) sits behind thin interfaces so tests can use fakes.
- Every change ships with tests; every bug fix starts with a test that reproduces it.
- Test hooks (`FOTOMETRO_TEST_HOOKS`) never go into the normal build.
- No magic numbers (constants in `lib/config`), no dynamic allocation in the main loop, no long `delay()` (use `millis()` state machines).
- `-Wall -Wextra` clean; format with `.clang-format`. Code and comments in English.
- UI theme: black background, green text only (`0x07E0` / `0x03E0`), highlights by inversion. Only exception: donation QR codes (black on white).
- Small, focused changes; no broad refactors without being asked.

## Git authorship (mandatory)

- **Rômulo Fernandes Evangelista is the only author** of every commit, push, tag, PR and issue.
- Agents do **not** commit, push, tag or rewrite history. Prepare changes and suggest a Conventional Commits message in English; Rômulo commits.
- Never add `Co-Authored-By`, "Generated with …", model names or any AI attribution anywhere (commits, PRs, issues, code, docs).
- Repo-local identity: `Rômulo Fernandes Evangelista <rsendoromulo@gmail.com>`. Do not touch global git config or signing keys.

## Secrets

The Codeberg token lives in a file in Rômulo's home, outside the repo. Never read it, print it, log it, copy it into the repo, or put it into a remote URL. Use the git credential helper or SSH.

## License

- Code (firmware, tests, scripts): **MIT** (`LICENSE`). Hardware, docs, images, STL: **CC BY 4.0** (`LICENSE-CC-BY-4.0`).
- Every code file starts with:

```cpp
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
```

- Never change the license or remove authorship notices without Rômulo's explicit request.

## README

Single `README.md` with all languages in this order: Português, Español, 中文, Русский, हिन्दी, اردو (inside `<div dir="rtl">`, code blocks outside it), English. Every section has the same content; when one language changes, update all of them. Images in `docs/images/` with relative paths.

## Donations

Do not invent new donation channels or change the donation data (Buy Me a Coffee `legendaryredfox`, Pix key `rsendoromulo@gmail.com`) without Rômulo's request.

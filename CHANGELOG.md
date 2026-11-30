# Changelog

All notable changes to this project are documented here. Versions follow
[Semantic Versioning](https://semver.org/).

## Unreleased

- Sensor carrier PCB v1.0 (KiCad 10): GY-302 on the HAT header, Gerbers,
  drill files, schematic, STEP model and assembly guide in
  `hardware/placa-sensor/`.

## v0.8.9 — 2026-11-30

First public release.

- Incident-light metering with a BH1750 (GY-302): fix two of ISO, aperture and
  shutter speed and the third is calculated, rounded to thirds, with the error
  in EV and OVER/UNDER outside the scales.
- Flat (no dome) and dome diffuser modes, each with its own constant and
  calibration offset.
- Auto-range (MTreg 31/69/254, H-Res and H-Res2) from ~0.1 lux to direct sun.
- Sensor pin auto-detection: GY-302 board on the HAT header (SDA G26, SCL G0),
  official M5Stack Hat DLight (SDA G0, SCL G26) or the Grove port (G32/G33).
- Quick edit of the fixed values with the PWR button; full settings menu
  (ISO, aperture, shutter, compensation, diffuser, sleep timeout, brightness,
  calibration, power off).
- Deep sleep after inactivity (default 10 s), wake on button A with the last
  reading; battery icon with charging indicator; debug screen with current,
  voltage and measured sleep consumption.
- Green-on-black terminal theme, automatic screen rotation, default brightness
  50 %.
- Screen text in English (default) or Portuguese, chosen in the menu.
- "Apoie" screen with Pix (BR Code) and Buy Me a Coffee QR codes.
- Unit tests (host), on-device tests and serial E2E tests; merged release
  image built by `scripts/release.sh`.

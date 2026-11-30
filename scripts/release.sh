#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#
# Builds the release firmware and merges it into one .bin written at 0x0, for
# M5Burner and ESP Web Tools:
#
#   scripts/release.sh            -> dist/fotometro-m5-vX.Y.Z.bin (+ .sha256)
#   scripts/release.sh --flash    -> also writes it to the Stick at 0x0 to test it
#
# The version comes from [common] version in platformio.ini. Offsets are the
# Arduino-ESP32 defaults (bootloader 0x1000, partitions 0x8000, boot_app0
# 0xe000, app 0x10000); check them against `pio run -t upload -v` if the
# partition table changes.

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ENV="m5stickc-plus"
PIO="${PIO:-$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")}"
PY="$HOME/.platformio/penv/bin/python"
ESPTOOL="$HOME/.platformio/packages/tool-esptoolpy/esptool.py"
BOOT_APP0="$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
PORT="${FOTOMETRO_PORT:-/dev/ttyUSB0}"

cd "$ROOT"
VERSION="$(sed -n 's/^version *= *\([0-9][0-9.]*\).*/\1/p' platformio.ini | head -n 1)"
[[ -n "$VERSION" ]] || { echo "version not found in platformio.ini" >&2; exit 1; }
BUILD=".pio/build/$ENV"
OUT="dist/fotometro-m5-v$VERSION.bin"

for f in "$ESPTOOL" "$BOOT_APP0"; do
    [[ -f "$f" ]] || { echo "missing $f (run a build once to install it)" >&2; exit 1; }
done

"$PIO" run -e "$ENV"
mkdir -p dist
"$PY" "$ESPTOOL" --chip esp32 merge_bin -o "$OUT" \
    --flash_mode dio --flash_freq 40m --flash_size 4MB \
    0x1000 "$BUILD/bootloader.bin" \
    0x8000 "$BUILD/partitions.bin" \
    0xe000 "$BOOT_APP0" \
    0x10000 "$BUILD/firmware.bin"
(cd dist && sha256sum "$(basename "$OUT")" > "$(basename "$OUT").sha256")
echo "$OUT"

if [[ "${1:-}" == "--flash" ]]; then
    "$PY" "$ESPTOOL" --chip esp32 --port "$PORT" --baud 1500000 write_flash 0x0 "$OUT"
fi

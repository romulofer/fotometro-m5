// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

#include <cstdint>

// Phosphor-terminal theme: black background, green text only.
// Highlights use size, bright vs dark green, or inversion (green bg, black text).
namespace theme {

constexpr uint16_t kBackground = 0x0000;  // black
constexpr uint16_t kPrimary = 0x07E0;     // green: main text, computed value
constexpr uint16_t kSecondary = 0x03E0;   // dark green: fixed values, labels, EV

// Donation QR codes only (exception to the theme, for scan reliability)
constexpr uint16_t kQrForeground = 0x0000;
constexpr uint16_t kQrBackground = 0xFFFF;

}  // namespace theme

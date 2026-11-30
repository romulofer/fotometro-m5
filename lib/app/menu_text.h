// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Text for the menu and status line. Pure C++. ASCII only (the display fonts
// have no accented glyphs).

#include <cstddef>

#include "app.h"

namespace app {

constexpr size_t kTextBufSize = 24;

const char* paramName(Param p);       // "ISO", "ABERTURA", "VELOCIDADE"
const char* paramShortName(Param p);  // "ISO", "ABERT", "VELOC" (next to the result)
// Label of a menu item. The calibration item names the active diffuser
// ("CALIB PLANO" / "CALIB DOMO").
const char* menuLabel(MenuItem item, const settings::Settings& s);
// Value of a menu item; "CALC" for the calculated parameter, empty for items
// that open a screen.
char* menuValue(MenuItem item, const settings::Settings& s, char* buf, size_t size);

// Value of a parameter as shown on screen: "ISO 400", "f/5.6", "1/125".
char* formatParam(Param p, int index, char* buf, size_t size);
// Compensation in thirds: "0", "+1/3", "-2/3", "+1", "+1 1/3".
char* formatCompensation(int thirds, char* buf, size_t size);
// Calibration in tenths of EV: "0.0", "+0.3", "-1.2".
char* formatCalibration(int tenths, char* buf, size_t size);
const char* diffuserName(exposure::Diffuser d);  // "PLANO" / "DOMO"

}  // namespace app

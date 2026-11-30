// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Text for the menu and status line, in English or Portuguese. Pure C++.
// ASCII only (the display fonts have no accented glyphs).

#include <cstddef>

#include "app.h"
#include "i18n.h"

namespace app {

constexpr size_t kTextBufSize = 24;
// Label plus value of a menu row, in characters, so that both fit the screen
// with the "< >" marks of the value being edited.
constexpr size_t kMenuRowChars = 20;

// "ISO", "APERTURE", "SHUTTER" / "ISO", "ABERTURA", "VELOCIDADE"
const char* paramName(Param p, i18n::Lang lang);
// Next to the result: "ISO", "APERT", "SPEED" / "ISO", "ABERT", "VELOC"
const char* paramShortName(Param p, i18n::Lang lang);
// Label of a menu item, in the language of the settings. The calibration item
// names the active diffuser ("CALIB FLAT" / "CALIB DOME").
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
// "FLAT" / "DOME" / "PLANO" / "DOMO"
const char* diffuserName(exposure::Diffuser d, i18n::Lang lang);

}  // namespace app

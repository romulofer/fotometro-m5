// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Screen language. Pure C++, header only. Each on-screen text is written at
// its call site in both languages with tr(), so a missing translation is a
// compile error, not a blank label. ASCII only: the fonts have no accents.

#include <cstdint>

namespace i18n {

enum class Lang : uint8_t {
    En,  // default: M5Burner users are international
    Pt,
};
constexpr int kLangCount = 2;
constexpr Lang kDefaultLang = Lang::En;

constexpr const char* tr(Lang lang, const char* en, const char* pt) {
    return lang == Lang::Pt ? pt : en;
}

// Name of a language in itself, as the menu shows it.
constexpr const char* langName(Lang lang) { return tr(lang, "ENGLISH", "PORTUGUES"); }

}  // namespace i18n

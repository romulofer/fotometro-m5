// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#if defined(ARDUINO)

#include "ui.h"

#include <cstdio>
#include <cstring>

#include "config.h"
#include "coulomb.h"
#include "donate.h"
#include "format.h"
#include "menu_text.h"
#include "theme.h"

namespace ui {

using i18n::tr;

namespace {

using app::MenuItem;
using app::Param;

// Layout (landscape, 240 x 135).
constexpr int32_t kMargin = 6;
constexpr int32_t kTopY = 3;
constexpr int32_t kFixedY = 26;
constexpr int32_t kCalcY = 52;
constexpr int32_t kErrY = 94;
constexpr int32_t kBottomY = 116;
constexpr int32_t kMenuRowH = 22;
constexpr int32_t kMenuTopY = 22;
constexpr int kMenuVisibleRows = 5;
constexpr int32_t kInvertPad = 2;
constexpr int32_t kSmallLineH = 18;  // line pitch for kSmall text
constexpr int32_t kHintY = 116;      // bottom line with the button hints

// Support screen: 112 px fits a version-3 QR (29 modules) at 3 px per module
// plus the 4-module quiet zone, and leaves room for the caption below it.
constexpr int32_t kQrX = 2;
constexpr int32_t kQrY = 2;
constexpr int32_t kQrSize = 112;
constexpr int32_t kQrCaptionY = kQrY + kQrSize + 2;
constexpr int32_t kSupportTextX = kQrX + kQrSize + 8;

const lgfx::IFont* const kSmall = &fonts::Font2;            // 16 px
const lgfx::IFont* const kMedium = &fonts::FreeSans12pt7b;  // ~17 px cap height
const lgfx::IFont* const kLarge = &fonts::FreeSansBold24pt7b;

// Pix BR Code, built once (no allocation in the loop). Empty if the data in
// config.h is invalid.
const char* pixPayload() {
    static char payload[donate::kPixPayloadMax];
    static bool built = false;
    if (!built) {
        donate::buildPixPayload(config::kPixKey, config::kPixName, config::kPixCity, payload,
                                sizeof payload);
        built = true;
    }
    return payload;
}

int paramIndex(const settings::Settings& s, Param p) {
    return p == Param::Iso ? s.isoIdx : p == Param::Aperture ? s.apertureIdx : s.shutterIdx;
}

}  // namespace

bool Renderer::begin(M5GFX& display) {
    display_ = &display;
    canvas_.setColorDepth(16);
    return canvas_.createSprite(display.width(), display.height()) != nullptr;
}

void Renderer::drawInverted(const char* text, int32_t x, int32_t y, const lgfx::IFont* font) {
    canvas_.setFont(font);
    const int32_t w = canvas_.textWidth(text);
    const int32_t h = canvas_.fontHeight();
    canvas_.fillRect(x - kInvertPad, y - kInvertPad, w + 2 * kInvertPad, h + 2 * kInvertPad,
                     theme::kPrimary);
    canvas_.setTextColor(theme::kBackground);
    canvas_.drawString(text, x, y);
}

void Renderer::drawBattery(const BatteryStatus& b, int32_t right, int32_t y) {
    // Icon: 20 x 10 body with a 2 px nub, text to the left.
    constexpr int32_t kW = 20, kH = 10;
    const int32_t x = right - kW - 2;
    const uint16_t fg = b.low ? theme::kBackground : theme::kPrimary;
    const uint16_t bg = b.low ? theme::kPrimary : theme::kBackground;

    char text[12];
    if (b.percent < 0) {
        snprintf(text, sizeof text, "--%%");
    } else {
        snprintf(text, sizeof text, "%d%%", b.percent);
    }
    canvas_.setFont(kSmall);
    const int32_t tw = canvas_.textWidth(text);
    const int32_t boxX = x - tw - 4 - (b.charging ? 8 : 0);
    if (b.low) canvas_.fillRect(boxX - 2, y - 2, right - boxX + 4, kH + 8, bg);

    canvas_.setTextColor(fg);
    canvas_.drawString(text, boxX, y - 2);
    if (b.charging) {  // lightning bolt
        const int32_t bx = x - 8, by = y;
        canvas_.fillTriangle(bx + 4, by, bx, by + 6, bx + 3, by + 6, fg);
        canvas_.fillTriangle(bx + 3, by + 4, bx + 6, by + 4, bx + 1, by + kH, fg);
    }
    canvas_.drawRect(x, y, kW, kH, fg);
    canvas_.fillRect(x + kW, y + 3, 2, kH - 6, fg);
    if (b.percent > 0) {
        const int32_t fill = (kW - 4) * (b.percent > 100 ? 100 : b.percent) / 100;
        canvas_.fillRect(x + 2, y + 2, fill, kH - 4, fg);
    }
}

void Renderer::drawMeasure(const app::App& a, const BatteryStatus& battery) {
    const settings::Settings& s = a.settings();
    char buf[app::kTextBufSize];

    // Top line: diffuser, compensation (if any), battery.
    canvas_.setFont(kSmall);
    canvas_.setTextColor(theme::kSecondary);
    canvas_.drawString(app::diffuserName(s.diffuser, s.language), kMargin, kTopY);
    if (s.compThirds != 0) {
        char comp[12];  // "+3", "-2 2/3"...
        app::formatCompensation(s.compThirds, comp, sizeof comp);
        snprintf(buf, sizeof buf, "COMP %s", comp);
        canvas_.drawString(buf, kMargin + 60, kTopY);
    }
    drawBattery(battery, canvas_.width() - kMargin, kTopY + 2);

    // Fixed values.
    Param fixed[2];
    app::fixedParams(s.mode, fixed);
    // The one selected for a quick edit (PWR) is inverted.
    const std::optional<Param> quick = a.quickParam();
    canvas_.setFont(kMedium);
    for (int i = 0; i < 2; ++i) {
        app::formatParam(fixed[i], paramIndex(s, fixed[i]), buf, sizeof buf);
        const int32_t x = i == 0 ? kMargin : canvas_.width() / 2 + kMargin;
        if (quick == fixed[i]) {
            drawInverted(buf, x, kFixedY, kMedium);
        } else {
            canvas_.setTextColor(theme::kSecondary);
            canvas_.drawString(buf, x, kFixedY);
        }
    }

    // Calculated value (large). Dimmed while a new reading is on its way and
    // while it is the old reading restored after deep sleep (marked MEM).
    const std::optional<exposure::Solution> sol = a.solution();
    const bool stale = a.measureState() == app::MeasureState::Measuring || a.restored();
    canvas_.setFont(kLarge);
    canvas_.setTextColor(stale ? theme::kSecondary : theme::kPrimary);
    if (sol) {
        app::formatParam(s.mode, sol->index, buf, sizeof buf);
    } else {
        snprintf(buf, sizeof buf, "%s",
                 s.mode == Param::Iso ? "ISO --" : s.mode == Param::Aperture ? "f/--" : "--");
    }
    canvas_.drawString(buf, kMargin, kCalcY);

    // Which parameter is calculated (the ISO value already says "ISO").
    canvas_.setFont(kSmall);
    canvas_.setTextColor(theme::kSecondary);
    if (s.mode != Param::Iso) {
        const char* name = app::paramShortName(s.mode, s.language);
        const int32_t right = canvas_.width() - kMargin;
        canvas_.drawString("CALC", right - canvas_.textWidth("CALC"), kCalcY + 4);
        canvas_.drawString(name, right - canvas_.textWidth(name), kCalcY + 4 + kSmallLineH);
    }

    // Rounding error, and the MEM mark for a restored reading.
    if (sol && sol->flag == exposure::Flag::None) {
        char delta[12];  // "+0.2"...
        exposure::formatEvDelta(sol->roundErrEv, delta, sizeof delta);
        if (delta[0] != '\0') {
            snprintf(buf, sizeof buf, "%s EV", delta);
            canvas_.drawString(buf, kMargin, kErrY);
        }
    }
    if (a.restored()) {
        canvas_.setTextColor(theme::kPrimary);
        canvas_.drawString("MEM", canvas_.width() - kMargin - canvas_.textWidth("MEM"), kErrY);
    }

    // Bottom line: EV and flag / state, or the quick-edit hint.
    canvas_.setFont(kSmall);
    canvas_.setTextColor(theme::kSecondary);
    if (quick) {
        canvas_.setTextColor(theme::kPrimary);
        canvas_.drawString(tr(s.language, "A:+  B:-  PWR:next", "A:+  B:-  PWR:prox"), kMargin,
                           kBottomY);
    } else {
        switch (a.measureState()) {
            case app::MeasureState::Measuring: canvas_.drawString("...", kMargin, kBottomY); break;
            case app::MeasureState::NoSensor:
                drawInverted(tr(s.language, "NO SENSOR", "SEM SENSOR"), kMargin, kBottomY, kSmall);
                break;
            default: {
                exposure::formatEv100(a.ev100ef(), buf, sizeof buf);
                canvas_.drawString(buf, kMargin, kBottomY);
                if (a.saturated()) drawInverted("SAT", kMargin + 96, kBottomY, kSmall);
                break;
            }
        }
    }
    if (sol && sol->flag != exposure::Flag::None) {
        exposure::formatFlag(sol->flag, sol->outOfRangeEv, buf, sizeof buf);
        canvas_.setFont(kSmall);
        drawInverted(buf, canvas_.width() - kMargin - canvas_.textWidth(buf), kBottomY, kSmall);
    }
}

void Renderer::drawMenu(const app::App& a) {
    const settings::Settings& s = a.settings();
    char buf[app::kTextBufSize];
    canvas_.setFont(kSmall);
    canvas_.setTextColor(theme::kSecondary);
    const int sel = static_cast<int>(a.menuItem());
    if (a.editing()) {
        canvas_.drawString(tr(s.language, "EDIT  A:+  PWR:-  B:ok", "EDITA  A:+  PWR:-  B:ok"),
                           kMargin, kTopY);
    } else {
        snprintf(buf, sizeof buf, "MENU %d/%d", sel + 1, app::kMenuItemCount);
        canvas_.drawString(buf, kMargin, kTopY);
        const char* hint = tr(s.language, "B:next PWR:prev", "B:prox PWR:ant");
        canvas_.drawString(hint, canvas_.width() - kMargin - canvas_.textWidth(hint), kTopY);
    }

    int first = sel - kMenuVisibleRows / 2;
    if (first < 0) first = 0;
    if (first > app::kMenuItemCount - kMenuVisibleRows) first = app::kMenuItemCount - kMenuVisibleRows;

    for (int row = 0; row < kMenuVisibleRows; ++row) {
        const int i = first + row;
        const auto item = static_cast<MenuItem>(i);
        const int32_t y = kMenuTopY + row * kMenuRowH;
        const bool selected = i == sel;
        app::menuValue(item, s, buf, sizeof buf);
        char shown[app::kTextBufSize + 4];
        if (selected && a.editing()) {
            snprintf(shown, sizeof shown, "< %s >", buf);  // the value being edited
        } else {
            snprintf(shown, sizeof shown, "%s", buf);
        }
        const int32_t valueX = canvas_.width() - kMargin - canvas_.textWidth(shown);
        const char* label = app::menuLabel(item, s);

        if (selected && !a.editing()) {
            canvas_.fillRect(0, y, canvas_.width(), kMenuRowH - 2, theme::kPrimary);
            canvas_.setTextColor(theme::kBackground);
            canvas_.drawString(label, kMargin, y + 2);
            canvas_.drawString(shown, valueX, y + 2);
        } else {
            canvas_.setTextColor(selected ? theme::kPrimary : theme::kSecondary);
            canvas_.drawString(label, kMargin, y + 2);
            if (selected) {
                drawInverted(shown, valueX, y + 2, kSmall);
            } else {
                canvas_.drawString(shown, valueX, y + 2);
            }
        }
    }
}

void Renderer::drawSupport(const app::App& a) {
    const i18n::Lang lang = a.settings().language;
    const bool pix = a.supportPage() == 0;  // Pix first
    canvas_.setFont(kSmall);
    if (pix) {
        const char* payload = pixPayload();
        if (payload[0] != '\0') {
            canvas_.qrcode(payload, kQrX, kQrY, kQrSize, 1, /*margin=*/true);
        } else {  // invalid Pix data in config.h
            canvas_.drawRect(kQrX, kQrY, kQrSize, kQrSize, theme::kSecondary);
            canvas_.setTextColor(theme::kSecondary);
            canvas_.drawString(tr(lang, "PIX ERROR", "ERRO PIX"), kQrX + 20, kQrY + kQrSize / 2 - 8);
        }
    } else {
        canvas_.qrcode(config::kBuyMeACoffeeUrl, kQrX, kQrY, kQrSize, 1, /*margin=*/true);
    }

    // Caption below the QR, centred on it.
    const char* caption = pix ? "Pix" : "Buy Me a Coffee";
    int32_t cx = kQrX + (kQrSize - canvas_.textWidth(caption)) / 2;
    if (cx < 0) cx = 0;
    canvas_.setTextColor(theme::kPrimary);
    canvas_.drawString(caption, cx, kQrCaptionY);

    canvas_.setTextColor(theme::kSecondary);
    if (pix) {  // the key in text too, split before the '@' to fit
        const char* at = std::strchr(config::kPixKey, '@');
        if (at != nullptr) {
            char user[32];
            snprintf(user, sizeof user, "%.*s", static_cast<int>(at - config::kPixKey),
                     config::kPixKey);
            canvas_.drawString(user, kSupportTextX, kQrY + 8);
            canvas_.drawString(at, kSupportTextX, kQrY + 8 + kSmallLineH);
        } else {
            canvas_.drawString(config::kPixKey, kSupportTextX, kQrY + 8);
        }
    }
    canvas_.drawString(tr(lang, "B: switch", "B: troca"), kSupportTextX, kHintY - kSmallLineH);
    canvas_.drawString(tr(lang, "A: back", "A: volta"), kSupportTextX, kHintY);
}

void Renderer::drawAbout(i18n::Lang lang) {
    canvas_.setFont(kMedium);
    canvas_.setTextColor(theme::kPrimary);
    canvas_.drawString("Fotometro M5", kMargin, 4);
    canvas_.setFont(kSmall);
    canvas_.setTextColor(theme::kSecondary);
    char buf[48];
    int32_t y = 30;
    const auto line = [&](const char* text) {
        canvas_.drawString(text, kMargin, y);
        y += kSmallLineH;
    };
    snprintf(buf, sizeof buf, "v%s", config::kVersion);
    line(buf);
    line(config::kAuthor);
    line("MIT / CC BY 4.0");
    // Repository URL without the scheme, split at its last '/' to fit.
    const char* url = config::kRepoUrl;
    if (const char* scheme = std::strstr(url, "://")) url = scheme + 3;
    const char* cut = std::strrchr(url, '/');
    if (cut != nullptr && cut != url) {
        snprintf(buf, sizeof buf, "%.*s", static_cast<int>(cut - url), url);
        line(buf);
        line(cut);
    } else {
        line(url);
    }
    const char* back = tr(lang, "A: back", "A: volta");
    canvas_.drawString(back, canvas_.width() - kMargin - canvas_.textWidth(back), kHintY);
}

void Renderer::drawDebug(const DebugInfo& d, i18n::Lang lang) {
    canvas_.setFont(kSmall);
    canvas_.setTextColor(theme::kSecondary);
    char buf[40];
    int32_t y = kTopY;
    const auto line = [&](const char* text) {
        canvas_.drawString(text, kMargin, y);
        y += kSmallLineH;
    };
    snprintf(buf, sizeof buf, "BAT %d mV  %ld mA", d.batteryMv, static_cast<long>(d.batteryMa));
    line(buf);
    snprintf(buf, sizeof buf, "%s %d%%  %s %d%%", tr(lang, "LEVEL", "NIVEL"), d.rawLevel,
             tr(lang, "AVG", "MEDIA"), d.smoothLevel);
    line(buf);
    line(d.charging ? tr(lang, "CHARGING", "CARREGANDO") : tr(lang, "NOT CHARGING", "NAO CARREGANDO"));
    if (d.hasReading) {
        snprintf(buf, sizeof buf, "RAW %u  MT %u  %s", d.raw, d.mtreg, d.hres2 ? "H2" : "H");
        line(buf);
        snprintf(buf, sizeof buf, "LUX %.2f", static_cast<double>(d.lux));
        line(buf);
    } else {
        line(tr(lang, "NO READING", "SEM LEITURA"));
    }
    line(power::formatSleepLine(d.sleepMa, d.sleepSeconds, lang, buf, sizeof buf));
    canvas_.drawString(tr(lang, "A: back", "A: volta"), kMargin, kHintY);
    power::formatDischargeLine(d.dischargedMah, lang, buf, sizeof buf);
    canvas_.drawString(buf, canvas_.width() - kMargin - canvas_.textWidth(buf), kHintY);
}

void Renderer::draw(const app::App& a, const BatteryStatus& battery, const DebugInfo& debug) {
    if (display_ == nullptr) return;
    canvas_.fillScreen(theme::kBackground);
    canvas_.setTextDatum(textdatum_t::top_left);
    switch (a.screen()) {
        case app::Screen::Measure: drawMeasure(a, battery); break;
        case app::Screen::Menu: drawMenu(a); break;
        case app::Screen::Support: drawSupport(a); break;
        case app::Screen::About: drawAbout(a.settings().language); break;
        case app::Screen::Debug: drawDebug(debug, a.settings().language); break;
    }
    canvas_.pushSprite(display_, 0, 0);
}

}  // namespace ui

#endif  // ARDUINO

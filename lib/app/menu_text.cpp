// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "menu_text.h"

#include <cstdio>
#include <cstdlib>

#include "config.h"
#include "format.h"

namespace app {

using i18n::tr;

const char* paramName(Param p, i18n::Lang l) {
    switch (p) {
        case Param::Iso: return "ISO";
        case Param::Aperture: return tr(l, "APERTURE", "ABERTURA");
        case Param::Shutter:
        default: return tr(l, "SHUTTER", "VELOCIDADE");
    }
}

const char* paramShortName(Param p, i18n::Lang l) {
    switch (p) {
        case Param::Iso: return "ISO";
        case Param::Aperture: return tr(l, "APERT", "ABERT");
        case Param::Shutter:
        default: return tr(l, "SPEED", "VELOC");
    }
}

const char* menuLabel(MenuItem item, const settings::Settings& s) {
    const i18n::Lang l = s.language;
    if (const std::optional<Param> p = menuParam(item)) return paramName(*p, l);
    switch (item) {
        case MenuItem::Compensation: return tr(l, "COMPENSATION", "COMPENSACAO");
        case MenuItem::Diffuser: return tr(l, "DIFFUSER", "DIFUSOR");
        case MenuItem::Calibration:
            return s.diffuser == exposure::Diffuser::Dome ? tr(l, "CALIB DOME", "CALIB DOMO")
                                                          : tr(l, "CALIB FLAT", "CALIB PLANO");
        case MenuItem::Timeout: return "TIMEOUT";
        case MenuItem::Brightness: return tr(l, "BRIGHTNESS", "BRILHO");
        case MenuItem::Language: return tr(l, "LANGUAGE", "IDIOMA");
        case MenuItem::Support: return tr(l, "SUPPORT", "APOIE");
        case MenuItem::About: return tr(l, "ABOUT", "SOBRE");
        case MenuItem::Debug: return "DEBUG";
        case MenuItem::PowerOff: return tr(l, "POWER OFF", "DESLIGAR");
        case MenuItem::Exit:
        default: return tr(l, "EXIT", "SAIR");
    }
}

char* formatParam(Param p, int index, char* buf, size_t size) {
    switch (p) {
        case Param::Iso: return exposure::formatIso(index, buf, size);
        case Param::Aperture: return exposure::formatAperture(index, buf, size);
        case Param::Shutter:
        default: snprintf(buf, size, "%s", exposure::shutterLabel(index)); return buf;
    }
}

char* formatCompensation(int thirds, char* buf, size_t size) {
    if (thirds == 0) {
        snprintf(buf, size, "0");
        return buf;
    }
    const char sign = thirds > 0 ? '+' : '-';
    const int a = std::abs(thirds);
    const int whole = a / 3;
    const int rem = a % 3;
    if (rem == 0) {
        snprintf(buf, size, "%c%d", sign, whole);
    } else if (whole == 0) {
        snprintf(buf, size, "%c%d/3", sign, rem);
    } else {
        snprintf(buf, size, "%c%d %d/3", sign, whole, rem);
    }
    return buf;
}

char* formatCalibration(int tenths, char* buf, size_t size) {
    if (tenths == 0) {
        snprintf(buf, size, "0.0");
        return buf;
    }
    const int a = std::abs(tenths);
    snprintf(buf, size, "%c%d.%d", tenths > 0 ? '+' : '-', a / 10, a % 10);
    return buf;
}

const char* diffuserName(exposure::Diffuser d, i18n::Lang l) {
    return d == exposure::Diffuser::Dome ? tr(l, "DOME", "DOMO") : tr(l, "FLAT", "PLANO");
}

char* menuValue(MenuItem item, const settings::Settings& s, char* buf, size_t size) {
    buf[0] = '\0';
    if (const std::optional<Param> p = menuParam(item)) {
        if (*p == s.mode) {  // calculated: not editable here
            snprintf(buf, size, "CALC");
            return buf;
        }
        const int idx = *p == Param::Iso        ? s.isoIdx
                        : *p == Param::Aperture ? s.apertureIdx
                                                : s.shutterIdx;
        return formatParam(*p, idx, buf, size);
    }
    switch (item) {
        case MenuItem::Compensation: return formatCompensation(s.compThirds, buf, size);
        case MenuItem::Diffuser:
            snprintf(buf, size, "%s", diffuserName(s.diffuser, s.language));
            break;
        case MenuItem::Calibration:
            return formatCalibration(s.calTenths[s.diffuser == exposure::Diffuser::Dome ? 1 : 0],
                                     buf, size);
        case MenuItem::Timeout: {
            const int t = settings::timeoutSeconds(s);
            if (t == 0) {
                snprintf(buf, size, "%s", tr(s.language, "NEVER", "NUNCA"));
            } else {
                snprintf(buf, size, "%d s", t);
            }
            break;
        }
        case MenuItem::Brightness: snprintf(buf, size, "%d%%", settings::brightnessPercent(s)); break;
        case MenuItem::Language: snprintf(buf, size, "%s", i18n::langName(s.language)); break;
        case MenuItem::PowerOff: snprintf(buf, size, "%s", tr(s.language, "hold A", "A longo")); break;
        default: break;
    }
    return buf;
}

}  // namespace app

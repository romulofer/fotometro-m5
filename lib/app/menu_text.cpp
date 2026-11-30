// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "menu_text.h"

#include <cstdio>
#include <cstdlib>

#include "config.h"
#include "format.h"

namespace app {

const char* paramName(Param p) {
    switch (p) {
        case Param::Iso: return "ISO";
        case Param::Aperture: return "ABERTURA";
        case Param::Shutter:
        default: return "VELOCIDADE";
    }
}

const char* paramShortName(Param p) {
    switch (p) {
        case Param::Iso: return "ISO";
        case Param::Aperture: return "ABERT";
        case Param::Shutter:
        default: return "VELOC";
    }
}

const char* menuLabel(MenuItem item, const settings::Settings& s) {
    if (const std::optional<Param> p = menuParam(item)) return paramName(*p);
    switch (item) {
        case MenuItem::Compensation: return "COMPENSACAO";
        case MenuItem::Diffuser: return "DIFUSOR";
        case MenuItem::Calibration:
            return s.diffuser == exposure::Diffuser::Dome ? "CALIB DOMO" : "CALIB PLANO";
        case MenuItem::Timeout: return "TIMEOUT";
        case MenuItem::Brightness: return "BRILHO";
        case MenuItem::Support: return "APOIE";
        case MenuItem::About: return "SOBRE";
        case MenuItem::Debug: return "DEBUG";
        case MenuItem::PowerOff: return "DESLIGAR";
        case MenuItem::Exit:
        default: return "SAIR";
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

const char* diffuserName(exposure::Diffuser d) {
    return d == exposure::Diffuser::Dome ? "DOMO" : "PLANO";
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
        case MenuItem::Diffuser: snprintf(buf, size, "%s", diffuserName(s.diffuser)); break;
        case MenuItem::Calibration:
            return formatCalibration(s.calTenths[s.diffuser == exposure::Diffuser::Dome ? 1 : 0],
                                     buf, size);
        case MenuItem::Timeout: {
            const int t = settings::timeoutSeconds(s);
            if (t == 0) {
                snprintf(buf, size, "NUNCA");
            } else {
                snprintf(buf, size, "%d s", t);
            }
            break;
        }
        case MenuItem::Brightness: snprintf(buf, size, "%d%%", settings::brightnessPercent(s)); break;
        case MenuItem::PowerOff: snprintf(buf, size, "A longo"); break;
        default: break;
    }
    return buf;
}

}  // namespace app

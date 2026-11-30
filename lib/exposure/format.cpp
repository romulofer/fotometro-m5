// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "format.h"

#include <cmath>
#include <cstdio>

namespace exposure {

namespace {

// Rounds to one decimal; returns 0.0f for values that would print as "-0.0".
float round1(float v) {
    float r = std::round(v * 10.0f) / 10.0f;
    return r == 0.0f ? 0.0f : r;
}

char* empty(char* buf, size_t size) {
    if (size > 0) buf[0] = '\0';
    return buf;
}

}  // namespace

char* formatAperture(int index, char* buf, size_t size) {
    if (size == 0) return buf;
    std::snprintf(buf, size, "f/%s", apertureLabel(index));
    return buf;
}

char* formatIso(int index, char* buf, size_t size) {
    if (size == 0) return buf;
    std::snprintf(buf, size, "ISO %s", isoLabel(index));
    return buf;
}

char* formatEvDelta(float ev, char* buf, size_t size) {
    if (size == 0) return buf;
    if (!std::isfinite(ev)) return empty(buf, size);
    float r = round1(ev);
    if (r == 0.0f) return empty(buf, size);
    std::snprintf(buf, size, "%+.1f", static_cast<double>(r));
    return buf;
}

char* formatEv100(std::optional<float> ev, char* buf, size_t size) {
    if (size == 0) return buf;
    if (!ev || !std::isfinite(*ev)) {
        std::snprintf(buf, size, "EV100 --");
    } else {
        std::snprintf(buf, size, "EV100 %.1f", static_cast<double>(round1(*ev)));
    }
    return buf;
}

char* formatFlag(Flag flag, float outOfRangeEv, char* buf, size_t size) {
    if (size == 0) return buf;
    if (flag == Flag::None) return empty(buf, size);
    const char* word = flag == Flag::Over ? "OVER" : "UNDER";
    if (!std::isfinite(outOfRangeEv)) {
        std::snprintf(buf, size, "%s", word);
    } else {
        std::snprintf(buf, size, "%s %.1f", word, static_cast<double>(round1(outOfRangeEv)));
    }
    return buf;
}

}  // namespace exposure

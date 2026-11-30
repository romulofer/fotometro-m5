// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "coulomb.h"

#include <cstdio>

namespace power {

namespace {
constexpr float kMahPerCountAt1Hz = 65536.0f * 0.5f / 3600.0f;
constexpr int kAdcRateBaseHz = 25;
constexpr int kAdcRateShift = 6;
constexpr uint8_t kAdcRateMask = 0x03;
constexpr float kSecondsPerHour = 3600.0f;
}  // namespace

float coulombCountsToMah(uint32_t counts, int adcRateHz) {
    if (adcRateHz <= 0) return 0.0f;
    return kMahPerCountAt1Hz * static_cast<float>(counts) / static_cast<float>(adcRateHz);
}

int adcRateHz(uint8_t reg84) {
    return kAdcRateBaseHz << ((reg84 >> kAdcRateShift) & kAdcRateMask);
}

std::optional<float> averageDischargeMa(float mahBefore, float mahAfter, int64_t seconds,
                                        int64_t minSeconds) {
    if (seconds <= 0 || seconds < minSeconds || mahAfter < mahBefore) return std::nullopt;
    return (mahAfter - mahBefore) * kSecondsPerHour / static_cast<float>(seconds);
}

char* formatSleepLine(std::optional<float> ma, int64_t seconds, i18n::Lang lang, char* buf,
                      size_t size) {
    if (size == 0) return buf;
    const char* word = i18n::tr(lang, "SLEEP", "SONO");
    if (!ma) {
        std::snprintf(buf, size, "%s --", word);
    } else {
        std::snprintf(buf, size, "%s %.2f mA %.1f h", word, static_cast<double>(*ma),
                      static_cast<double>(seconds) / static_cast<double>(kSecondsPerHour));
    }
    return buf;
}

char* formatDischargeLine(std::optional<float> mah, i18n::Lang lang, char* buf, size_t size) {
    if (size == 0) return buf;
    const char* word = i18n::tr(lang, "USED", "DESC");
    if (!mah) {
        std::snprintf(buf, size, "%s --", word);
    } else {
        std::snprintf(buf, size, "%s %.1f mAh", word, static_cast<double>(*mah));
    }
    return buf;
}

}  // namespace power

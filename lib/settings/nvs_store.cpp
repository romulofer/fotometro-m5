// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#if defined(ARDUINO)

#include "nvs_store.h"

namespace settings {

bool NvsStore::begin(const char* nvsNamespace) {
    open_ = prefs_.begin(nvsNamespace, /*readOnly=*/false);
    return open_;
}

void NvsStore::end() {
    if (open_) prefs_.end();
    open_ = false;
}

bool NvsStore::clear() { return open_ && prefs_.clear(); }

bool NvsStore::getInt(const char* key, int32_t& out) {
    if (!open_ || !prefs_.isKey(key)) return false;
    out = prefs_.getInt(key, 0);
    return true;
}

bool NvsStore::putInt(const char* key, int32_t value) {
    return open_ && prefs_.putInt(key, value) == sizeof(int32_t);
}

}  // namespace settings

#endif  // ARDUINO

#pragma once
#include <array>
struct Chord { int root = 0; bool minor = false; bool valid = false; };
// Reconoce mayores y menores (con inversiones). Una sola nota = mayor.
inline Chord recognise(const std::array<bool,128>& held)
{
    std::array<bool,12> pc{}; int lowest = -1, count = 0;
    for (int n = 36; n < 96; ++n) if (held[(size_t)n]) {
        if (lowest < 0) lowest = n;
        if (!pc[(size_t)(n % 12)]) { pc[(size_t)(n % 12)] = true; ++count; }
    }
    if (lowest < 0) return {};
    for (int i = 0; i < 12; ++i) {
        int r = (lowest + i) % 12;
        if (!pc[(size_t)r] || !pc[(size_t)((r + 7) % 12)]) continue;
        if (pc[(size_t)((r + 4) % 12)]) return { r, false, true };
        if (pc[(size_t)((r + 3) % 12)]) return { r, true, true };
    }
    int r = lowest % 12;
    return { r, count > 1 && pc[(size_t)((r + 3) % 12)], true };
}

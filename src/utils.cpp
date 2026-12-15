#include "utils.hpp"

#include <algorithm>
#include <cstdio>

namespace AF::Utils {

namespace {
uint32_t g_rng_state = 0x12345678u;

uint32_t NextU32() {
    uint32_t x = g_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng_state = x;
    return x;
}
}  // namespace

void SeedRNG(uint32_t seed) {
    g_rng_state = (seed == 0u) ? 0x12345678u : seed;
}

int RandomInt(int min_val, int max_val) {
    if (max_val <= min_val) return min_val;
    uint32_t span = static_cast<uint32_t>(max_val - min_val) + 1u;
    return min_val + static_cast<int>(NextU32() % span);
}

float RandomFloat(float min_val, float max_val) {
    if (max_val <= min_val) return min_val;
    float norm = static_cast<float>(NextU32() & 0xFFFFu) / 65535.0f;
    return min_val + norm * (max_val - min_val);
}

float Clamp(float v, float min_val, float max_val) {
    return (v < min_val) ? min_val : ((v > max_val) ? max_val : v);
}

int ClampInt(int v, int min_val, int max_val) {
    return (v < min_val) ? min_val : ((v > max_val) ? max_val : v);
}

uint8_t ClampU8(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<uint8_t>(v);
}

Color ColorLerp(Color a, Color b, float t) {
    float ct = Clamp(t, 0.0f, 1.0f);
    return Color{
        ClampU8(static_cast<int>(a.r + (static_cast<float>(b.r) - a.r) * ct)),
        ClampU8(static_cast<int>(a.g + (static_cast<float>(b.g) - a.g) * ct)),
        ClampU8(static_cast<int>(a.b + (static_cast<float>(b.b) - a.b) * ct)),
        ClampU8(static_cast<int>(a.a + (static_cast<float>(b.a) - a.a) * ct))
    };
}

std::string FormatNumber(int value) {
    bool negative = value < 0;
    unsigned int abs_val = negative ? static_cast<unsigned int>(-(value + 1)) + 1u
                                    : static_cast<unsigned int>(value);
    char digits[32];
    int len = std::snprintf(digits, sizeof(digits), "%u", abs_val);
    if (len <= 0) return "0";

    std::string out;
    out.reserve(static_cast<size_t>(len) + 8u);
    if (negative) out.push_back('-');

    for (int i = 0; i < len; ++i) {
        int remaining = len - i;
        if (i > 0 && (remaining % 3 == 0)) {
            out.push_back('.');
        }
        out.push_back(digits[i]);
    }
    return out;
}

std::string FormatTime(float seconds) {
    if (seconds < 0.0f) seconds = 0.0f;
    int total = static_cast<int>(seconds);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;

    char buf[32];
    if (h > 0) {
        std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", h, m, s);
    } else {
        std::snprintf(buf, sizeof(buf), "%d:%02d", m, s);
    }
    return std::string(buf);
}

}  // namespace AF::Utils

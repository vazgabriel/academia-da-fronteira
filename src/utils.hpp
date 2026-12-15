#pragma once

#include <cstdint>
#include <string>
#include "raylib.h"

namespace AF::Utils {

void SeedRNG(uint32_t seed);
int RandomInt(int min_val, int max_val);
float RandomFloat(float min_val, float max_val);

float Clamp(float v, float min_val, float max_val);
int ClampInt(int v, int min_val, int max_val);
uint8_t ClampU8(int v);

Color ColorLerp(Color a, Color b, float t);
std::string FormatNumber(int value);
std::string FormatTime(float seconds);

}  // namespace AF::Utils

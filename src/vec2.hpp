#pragma once

#include "types.hpp"

#include <cmath>
#include "raylib.h"

namespace AF {

inline Vector2 operator+(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vector2 operator-(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vector2 operator*(Vector2 v, float s)   { return {v.x * s, v.y * s}; }
inline Vector2 operator*(float s, Vector2 v)   { return {v.x * s, v.y * s}; }

inline Vector2& operator+=(Vector2& a, Vector2 b) { a.x += b.x; a.y += b.y; return a; }
inline Vector2& operator-=(Vector2& a, Vector2 b) { a.x -= b.x; a.y -= b.y; return a; }
inline Vector2& operator*=(Vector2& v, float s)   { v.x *= s; v.y *= s; return v; }

inline float Vec2Length(Vector2 v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline Vector2 Vec2Normalized(Vector2 v) {
    float len = Vec2Length(v);
    if (len > 0.0001f) {
        return {v.x / len, v.y / len};
    }
    return {0.0f, 0.0f};
}

inline float Vec2Distance(Vector2 a, Vector2 b) {
    return Vec2Length(a - b);
}

inline Vector2 Vec2Lerp(Vector2 a, Vector2 b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

inline Vector2 FacingToVec(FacingDir dir) {
    switch (dir) {
        case FacingDir::Down:  return {0.0f, 1.0f};
        case FacingDir::Up:    return {0.0f, -1.0f};
        case FacingDir::Left:  return {-1.0f, 0.0f};
        case FacingDir::Right: return {1.0f, 0.0f};
    }
    return {0.0f, 1.0f};
}

inline bool RectOverlaps(Rectangle a, Rectangle b) {
    return (a.x < b.x + b.width) && (a.x + a.width > b.x) &&
           (a.y < b.y + b.height) && (a.y + a.height > b.y);
}

}  // namespace AF

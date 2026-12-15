#include "particle.hpp"
#include "utils.hpp"
#include "vec2.hpp"

#include <cmath>

namespace AF::ParticleSys {

void Init(SimState& sim) {
    sim.particles.fill(Particle{});
}

Particle* Spawn(SimState& sim, Vector2 pos, Vector2 vel, Color start_color,
                Color end_color, float life, float size, ParticleType type) {
    if (life <= 0.0f) return nullptr;
    for (Particle& p : sim.particles) {
        if (!p.active) {
            p.active = true;
            p.pos = pos;
            p.vel = vel;
            p.start_color = start_color;
            p.end_color = end_color;
            p.life = life;
            p.max_life = life;
            p.size = size;
            p.rotation = 0.0f;
            p.type = type;
            return &p;
        }
    }
    return nullptr;
}

void SpawnBurst(SimState& sim, Vector2 pos, int count, Color start_color,
                Color end_color, float life, float size, ParticleType type,
                float speed_min, float speed_max) {
    for (int i = 0; i < count; ++i) {
        float angle = Utils::RandomFloat(0.0f, 6.2831853f);
        float speed = Utils::RandomFloat(speed_min, speed_max);
        Vector2 vel = {std::cos(angle) * speed, std::sin(angle) * speed};
        Color jitter = {
            Utils::ClampU8(static_cast<int>(start_color.r) + Utils::RandomInt(-15, 15)),
            Utils::ClampU8(static_cast<int>(start_color.g) + Utils::RandomInt(-15, 15)),
            Utils::ClampU8(static_cast<int>(start_color.b) + Utils::RandomInt(-15, 15)),
            start_color.a
        };
        Spawn(sim, pos, vel, jitter, end_color, life, size, type);
    }
}

void UpdateAll(SimState& sim, float dt) {
    for (Particle& p : sim.particles) {
        if (!p.active) continue;
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.active = false;
            continue;
        }
        p.pos += p.vel * dt;
        float drag = Utils::Clamp(1.0f - 2.0f * dt, 0.0f, 1.0f);
        p.vel *= drag;
        p.rotation += dt * 2.0f;
    }
}

void DrawAll(const SimState& sim) {
#ifdef AF_HEADLESS
    (void)sim;
#else
    for (const Particle& p : sim.particles) {
        if (!p.active) continue;
        float t = (p.max_life > 0.0f) ? (1.0f - p.life / p.max_life) : 1.0f;
        Color c = Utils::ColorLerp(p.start_color, p.end_color, t);
        c.a = Utils::ClampU8(static_cast<int>(c.a * (1.0f - t)));

        int s = static_cast<int>(p.size);
        if (s < 1) s = 1;
        DrawRectangle(static_cast<int>(p.pos.x) - s / 2,
                      static_cast<int>(p.pos.y) - s / 2, s, s, c);
    }
#endif
}

}  // namespace AF::ParticleSys

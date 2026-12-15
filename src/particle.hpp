#pragma once

#include "types.hpp"

namespace AF::ParticleSys {

void Init(SimState& sim);
void UpdateAll(SimState& sim, float dt);
void DrawAll(const SimState& sim);

Particle* Spawn(SimState& sim, Vector2 pos, Vector2 vel, Color start_color,
                Color end_color, float life, float size, ParticleType type);
void SpawnBurst(SimState& sim, Vector2 pos, int count, Color start_color,
                Color end_color, float life, float size, ParticleType type,
                float speed_min, float speed_max);

}  // namespace AF::ParticleSys

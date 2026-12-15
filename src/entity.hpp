#pragma once

#include "types.hpp"

namespace AF::EntitySys {

void ClearAll(SimState& sim);
void ClearNonPlayer(SimState& sim);

Entity* Create(SimState& sim, EntityType type, Vector2 pos);
void Destroy(SimState& sim, Entity& ent);
int CountActive(const SimState& sim);

Entity* SpawnPlayer(SimState& sim, Vector2 pos, PlayerClass cls);
Entity* SpawnNPC(SimState& sim, Vector2 pos, int npc_id, int dialogue_id);
Entity* SpawnEnemy(SimState& sim, EnemyType type, Vector2 pos);
Entity* SpawnProjectile(SimState& sim, Vector2 pos, Vector2 vel, int damage,
                        int owner_index, SkillID skill_id, ProjEffect effect);
Entity* SpawnChest(SimState& sim, Vector2 pos, int chest_id, ItemID loot, uint8_t qty);
Entity* SpawnItemDrop(SimState& sim, Vector2 pos, ItemID item_id, uint8_t qty);
void SpawnMapEntities(SimState& sim, int map_id);

Entity* FindNearestEnemy(SimState& sim, Vector2 pos, float max_dist);
Entity* FindNearestNPC(SimState& sim, Vector2 pos, float max_dist);

void UpdateAll(SimState& sim, float dt, const InputState& input);
void DrawAllYSorted(const SimState& sim);
void DebugDrawHitboxes(const SimState& sim);

}  // namespace AF::EntitySys

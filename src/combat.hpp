#pragma once

#include "types.hpp"

namespace AF::Combat {

int CalculateDamage(int attacker_atk, int defender_def, int skill_mult, bool is_critical);
int GetPlayerAttack(const SimState& sim);
int GetPlayerDefense(const SimState& sim);

void PlayerBasicAttack(SimState& sim);
bool PlayerUseEquippedSkill(SimState& sim, int equipped_slot);

void ApplyDamageToEnemy(SimState& sim, Entity& enemy, int damage, Vector2 knockback, bool is_critical = false);
void ApplyDamageToPlayer(SimState& sim, int raw_damage, Vector2 knockback);

void SpawnDamageNumber(SimState& sim, Vector2 pos, int value, bool is_critical, bool is_heal);
void UpdateDamageNumbers(SimState& sim, float dt);
void DrawDamageNumbers(const SimState& sim);

}  // namespace AF::Combat

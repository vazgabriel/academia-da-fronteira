#include "combat.hpp"
#include "audio.hpp"
#include "data_tables.hpp"
#include "entity.hpp"
#include "game.hpp"
#include "particle.hpp"
#include "utils.hpp"
#include "vec2.hpp"

#include <cmath>
#include <cstdio>

namespace AF::Combat {

int CalculateDamage(int attacker_atk, int defender_def, int skill_mult, bool is_critical) {
    int base = (attacker_atk * skill_mult) / 100;
    int damage = base - (defender_def / 2);
    if (damage < 1) damage = 1;

    int variance = (Utils::RandomInt(-10, 10) * damage) / 100;
    damage += variance;
    if (damage < 1) damage = 1;

    if (is_critical) {
        damage = static_cast<int>(static_cast<float>(damage) * CRITICAL_MULTIPLIER);
    }
    return damage;
}

int GetPlayerAttack(const SimState& sim) {
    const Data::ClassDef& cdef = Data::GetClassDef(sim.player_class);
    const Data::ItemDef& wdef = Data::GetItemDef(sim.equipped_weapon);
    return cdef.base_atk + (sim.player_level - 1) * cdef.atk_per_level + wdef.atk_bonus;
}

int GetPlayerDefense(const SimState& sim) {
    const Data::ClassDef& cdef = Data::GetClassDef(sim.player_class);
    const Data::ItemDef& adef = Data::GetItemDef(sim.equipped_armor);
    return cdef.base_def + (sim.player_level - 1) * cdef.def_per_level + adef.def_bonus;
}

void SpawnDamageNumber(SimState& sim, Vector2 pos, int value, bool is_critical, bool is_heal) {
    for (DamageNumber& dn : sim.damage_numbers) {
        if (!dn.active) {
            dn.active = true;
            dn.pos = pos;
            dn.vel = {Utils::RandomFloat(-10.0f, 10.0f), -26.0f};
            dn.value = value;
            dn.is_critical = is_critical;
            dn.is_heal = is_heal;
            dn.life = 0.75f;
            dn.max_life = 0.75f;
            dn.color = is_heal ? LIME : (is_critical ? GOLD : WHITE);
            return;
        }
    }
}

void UpdateDamageNumbers(SimState& sim, float dt) {
    for (DamageNumber& dn : sim.damage_numbers) {
        if (!dn.active) continue;
        dn.life -= dt;
        if (dn.life <= 0.0f) {
            dn.active = false;
            continue;
        }
        dn.pos += dn.vel * dt;
        dn.vel.y += 45.0f * dt;
    }
}

void DrawDamageNumbers(const SimState& sim) {
#ifdef AF_HEADLESS
    (void)sim;
#else
    for (const DamageNumber& dn : sim.damage_numbers) {
        if (!dn.active) continue;
        float alpha = (dn.max_life > 0.0f) ? (dn.life / dn.max_life) : 0.0f;
        Color c = dn.color;
        c.a = Utils::ClampU8(static_cast<int>(255.0f * alpha));
        char buf[16];
        if (dn.is_heal) {
            std::snprintf(buf, sizeof(buf), "+%d", dn.value);
        } else {
            std::snprintf(buf, sizeof(buf), "%d", dn.value);
        }
        DrawText(buf, static_cast<int>(dn.pos.x) - 6, static_cast<int>(dn.pos.y) - 10, 8, c);
    }
#endif
}

void ApplyDamageToEnemy(SimState& sim, Entity& enemy, int damage, Vector2 knockback, bool is_critical) {
    if (!enemy.active || enemy.type != EntityType::Enemy || enemy.hp <= 0) return;

    enemy.hp -= damage;
    if (enemy.hp < 0) enemy.hp = 0;

    sim.hitstop_timer = HITSTOP_TIME;
    sim.screen_shake_intensity = 1.5f;

    enemy.knockback_vel += knockback;
    enemy.flash_timer = HIT_FLASH_TIME;
    enemy.stun_timer = 0.25f;
    enemy.enemy.ai_state = AIState::Stunned;

    SpawnDamageNumber(sim, Vector2{enemy.pos.x, enemy.pos.y - 12.0f}, damage, is_critical, false);
    ParticleSys::SpawnBurst(sim, enemy.pos, 5, WHITE, RED, 0.25f, 2.0f, ParticleType::HitSpark, 25.0f, 65.0f);
    Audio::PlaySFX(SFXID::HitEnemy);

    if (enemy.hp <= 0) {
        const Data::EnemyDef& edef = Data::GetEnemyDef(enemy.enemy.enemy_type);
        Game::AddXP(sim, edef.xp_reward);
        Game::AddGold(sim, edef.gold_reward);

        if (Utils::RandomInt(0, 99) < 35) {
            ItemID drop_item = (Utils::RandomInt(0, 1) == 0) ? ItemID::PotionSmall : ItemID::HerbGreen;
            EntitySys::SpawnItemDrop(sim, enemy.pos, drop_item, 1);
        }

        ParticleSys::SpawnBurst(sim, enemy.pos, 10, MAROON, ORANGE, 0.45f, 3.0f, ParticleType::Death, 25.0f, 75.0f);
        Audio::PlaySFX(SFXID::EnemyDeath);
        enemy.active = false;
    }
}

void ApplyDamageToPlayer(SimState& sim, int raw_damage, Vector2 knockback) {
    Entity* player = Game::GetPlayer(sim);
    if (!player || !player->active || player->hp <= 0) return;
    if (player->invuln_timer > 0.0f) return;

    int def = GetPlayerDefense(sim);
    int damage = raw_damage - (def / 2);
    if (damage < 1) damage = 1;

    if ((player->status_flags & STATUS_IRON_STANCE) != 0 && player->buff_timer > 0.0f) {
        damage = (damage + 1) / 2;
    }

    player->hp -= damage;
    if (player->hp < 0) player->hp = 0;

    player->invuln_timer = PLAYER_INVULN_TIME;
    player->flash_timer = HIT_FLASH_TIME;
    player->knockback_vel += knockback;
    sim.hitstop_timer = HITSTOP_TIME;
    sim.screen_shake_intensity = 2.0f;

    SpawnDamageNumber(sim, Vector2{player->pos.x, player->pos.y - 18.0f}, damage, false, false);
    ParticleSys::SpawnBurst(sim, player->pos, 6, RED, WHITE, 0.25f, 2.0f, ParticleType::HitSpark, 20.0f, 60.0f);
    Audio::PlaySFX(SFXID::HitPlayer);

    if (player->hp <= 0) {
        Game::ChangeState(sim, GameStateType::GameOver);
    }
}

void PlayerBasicAttack(SimState& sim) {
    Entity* player = Game::GetPlayer(sim);
    if (!player || !player->active || player->attack_timer > 0.0f) return;

    int atk = GetPlayerAttack(sim);
    Vector2 dir = FacingToVec(player->facing);
    player->attack_timer = 0.26f;

    if (sim.player_class == PlayerClass::Archer) {
        EntitySys::SpawnProjectile(sim, player->pos + dir * 8.0f, dir * 220.0f, atk,
                                   sim.player_index, SkillID::None, ProjEffect::Normal);
        Audio::PlaySFX(SFXID::ArrowShoot);
        return;
    }

    if (sim.player_class == PlayerClass::Mage) {
        EntitySys::SpawnProjectile(sim, player->pos + dir * 8.0f, dir * 180.0f, atk,
                                   sim.player_index, SkillID::None, ProjEffect::Homing);
        Audio::PlaySFX(SFXID::MagicShoot);
        return;
    }

    // Aprendiz e Espadachim: hitbox melee frontal
    float reach = (sim.player_class == PlayerClass::Swordsman) ? 18.0f : 14.0f;
    Vector2 center = player->pos + dir * (reach * 0.65f);
    Rectangle box = {center.x - reach * 0.5f, center.y - reach * 0.5f, reach, reach};
    Audio::PlaySFX(SFXID::SwordSwing);

    for (Entity& ent : sim.entities) {
        if (!ent.active || ent.type != EntityType::Enemy || ent.hp <= 0) continue;
        if (RectOverlaps(box, ent.hurtbox)) {
            const Data::EnemyDef& edef = Data::GetEnemyDef(ent.enemy.enemy_type);
            int dmg = CalculateDamage(atk, edef.base_def, 100, false);
            ApplyDamageToEnemy(sim, ent, dmg, dir * 95.0f, false);
        }
    }
}

bool PlayerUseEquippedSkill(SimState& sim, int equipped_slot) {
    Entity* player = Game::GetPlayer(sim);
    if (!player || !player->active) return false;
    if (equipped_slot < 0 || equipped_slot >= EQUIPPED_SKILL_SLOTS) return false;

    int skill_idx = sim.equipped_skills[static_cast<size_t>(equipped_slot)];
    if (skill_idx < 0 || skill_idx >= MAX_CLASS_SKILLS) return false;

    SkillRuntime& rt = sim.skills[static_cast<size_t>(skill_idx)];
    if (!rt.unlocked || rt.id == SkillID::None || rt.cooldown_timer > 0.0f) return false;
    if (player->mp < rt.mana_cost) return false;

    const Data::SkillDef& def = Data::GetSkillDef(rt.id);
    player->mp -= rt.mana_cost;
    rt.cooldown_timer = rt.cooldown;

    int atk = GetPlayerAttack(sim);
    Vector2 dir = FacingToVec(player->facing);

    switch (rt.id) {
        case SkillID::SwordsmanCircular: {
            for (Entity& ent : sim.entities) {
                if (!ent.active || ent.type != EntityType::Enemy || ent.hp <= 0) continue;
                float dist = Vec2Distance(ent.pos, player->pos);
                if (dist <= def.radius) {
                    Vector2 kb = Vec2Normalized(ent.pos - player->pos) * 110.0f;
                    const Data::EnemyDef& edef = Data::GetEnemyDef(ent.enemy.enemy_type);
                    int dmg = CalculateDamage(atk, edef.base_def, def.damage_mult, false);
                    ApplyDamageToEnemy(sim, ent, dmg, kb, false);
                }
            }
            ParticleSys::SpawnBurst(sim, player->pos, 12, ORANGE, RED, 0.35f, 3.0f, ParticleType::Spark, 50.0f, 90.0f);
            return true;
        }
        case SkillID::SwordsmanIronStance: {
            player->status_flags |= STATUS_IRON_STANCE;
            player->buff_timer = def.duration;
            ParticleSys::SpawnBurst(sim, player->pos, 8, GOLD, YELLOW, 0.4f, 3.0f, ParticleType::Spark, 15.0f, 40.0f);
            return true;
        }
        case SkillID::ArcherTripleShot: {
            constexpr float kAngles[3] = {-0.26f, 0.0f, 0.26f};
            for (float a : kAngles) {
                float c = std::cos(a);
                float s = std::sin(a);
                Vector2 v = {(dir.x * c - dir.y * s) * 230.0f, (dir.x * s + dir.y * c) * 230.0f};
                int dmg = (atk * def.damage_mult) / 100;
                EntitySys::SpawnProjectile(sim, player->pos + dir * 6.0f, v, dmg,
                                           sim.player_index, rt.id, ProjEffect::Normal);
            }
            return true;
        }
        case SkillID::ArcherAgileStep: {
            player->dash_timer = PLAYER_DASH_DURATION;
            player->dash_dir = dir * -1.0f;
            player->invuln_timer = def.duration;
            ParticleSys::SpawnBurst(sim, player->pos, 6, LIGHTGRAY, WHITE, 0.25f, 2.0f, ParticleType::Dust, 15.0f, 45.0f);
            return true;
        }
        case SkillID::MageArcaneSpark: {
            int dmg = (atk * def.damage_mult) / 100;
            EntitySys::SpawnProjectile(sim, player->pos + dir * 8.0f, dir * 200.0f, dmg,
                                       sim.player_index, rt.id, ProjEffect::Homing);
            return true;
        }
        case SkillID::MageShockwave: {
            for (Entity& ent : sim.entities) {
                if (!ent.active || ent.type != EntityType::Enemy || ent.hp <= 0) continue;
                float dist = Vec2Distance(ent.pos, player->pos);
                if (dist <= def.radius) {
                    Vector2 kb = Vec2Normalized(ent.pos - player->pos) * 160.0f;
                    const Data::EnemyDef& edef = Data::GetEnemyDef(ent.enemy.enemy_type);
                    int dmg = CalculateDamage(atk, edef.base_def, def.damage_mult, false);
                    ApplyDamageToEnemy(sim, ent, dmg, kb, false);
                }
            }
            ParticleSys::SpawnBurst(sim, player->pos, 16, SKYBLUE, WHITE, 0.35f, 3.0f, ParticleType::MagicCast, 60.0f, 110.0f);
            return true;
        }
        default:
            // Skills de niveis 7 e 10 serao implementadas na T6.1
            return true;
    }
}

}  // namespace AF::Combat

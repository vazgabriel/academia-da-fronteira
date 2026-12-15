#include "entity.hpp"
#include "audio.hpp"
#include "combat.hpp"
#include "data_tables.hpp"
#include "game.hpp"
#include "map.hpp"
#include "particle.hpp"
#include "utils.hpp"
#include "vec2.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace AF::EntitySys {

namespace {

void SyncBoxes(Entity& ent, float hb_w, float hb_h, float hurt_w, float hurt_h) {
    ent.hitbox = Rectangle{ent.pos.x - hb_w * 0.5f, ent.pos.y - hb_h, hb_w, hb_h};
    ent.hurtbox = Rectangle{ent.pos.x - hurt_w * 0.5f, ent.pos.y - hurt_h, hurt_w, hurt_h};
}

void MoveWithSlidingCollision(Entity& ent, Vector2 total_vel, float dt, float hb_w, float hb_h) {
    Vector2 next_x = {ent.pos.x + total_vel.x * dt, ent.pos.y};
    Rectangle test_x = {next_x.x - hb_w * 0.5f, next_x.y - hb_h, hb_w, hb_h};
    if (!MapSys::CheckCollision(test_x)) {
        ent.pos.x = next_x.x;
    }

    Vector2 next_y = {ent.pos.x, ent.pos.y + total_vel.y * dt};
    Rectangle test_y = {next_y.x - hb_w * 0.5f, next_y.y - hb_h, hb_w, hb_h};
    if (!MapSys::CheckCollision(test_y)) {
        ent.pos.y = next_y.y;
    }
}

void DecayKnockback(Entity& ent, float dt) {
    float decay = Utils::Clamp(1.0f - KNOCKBACK_DECAY * dt, 0.0f, 1.0f);
    ent.knockback_vel *= decay;
    if (Vec2Length(ent.knockback_vel) < 2.0f) {
        ent.knockback_vel = {0.0f, 0.0f};
    }
}

void TickCommonTimers(Entity& ent, float dt) {
    if (ent.invuln_timer > 0.0f) ent.invuln_timer = std::max(0.0f, ent.invuln_timer - dt);
    if (ent.flash_timer > 0.0f)  ent.flash_timer = std::max(0.0f, ent.flash_timer - dt);
    if (ent.stun_timer > 0.0f)   ent.stun_timer = std::max(0.0f, ent.stun_timer - dt);
    if (ent.attack_timer > 0.0f) ent.attack_timer = std::max(0.0f, ent.attack_timer - dt);
    if (ent.buff_timer > 0.0f) {
        ent.buff_timer = std::max(0.0f, ent.buff_timer - dt);
        if (ent.buff_timer <= 0.0f) ent.status_flags &= ~STATUS_IRON_STANCE;
    }
}

bool IsChestOpened(const SimState& sim, int chest_id) {
    if (chest_id < 0 || chest_id >= MAX_OPENED_CHEST_BYTES * 8) return false;
    return (sim.opened_chests[static_cast<size_t>(chest_id / 8)] & (1u << (chest_id % 8))) != 0;
}

void MarkChestOpened(SimState& sim, int chest_id) {
    if (chest_id < 0 || chest_id >= MAX_OPENED_CHEST_BYTES * 8) return;
    sim.opened_chests[static_cast<size_t>(chest_id / 8)] |= static_cast<uint8_t>(1u << (chest_id % 8));
}

void UpdatePlayer(SimState& sim, Entity& player, float dt, const InputState& input) {
    TickCommonTimers(player, dt);

    // Abrir menu de pausa
    if (input.cancel_pressed) {
        Game::ChangeState(sim, GameStateType::Menu);
        return;
    }

    // Troca de classe de debug (somente quando debug_mode ativo, sem duplicar entidade)
    if (sim.debug_mode && input.debug_class_switch >= 1 && input.debug_class_switch <= 4) {
        Game::SwitchClass(sim, static_cast<PlayerClass>(input.debug_class_switch - 1));
    }

    const Data::ClassDef& cdef = Data::GetClassDef(sim.player_class);
    Vector2 move_dir = Vec2Normalized(Vector2{input.move_x, input.move_y});

    if (player.dash_timer > 0.0f) {
        player.dash_timer = std::max(0.0f, player.dash_timer - dt);
        player.move_vel = player.dash_dir * PLAYER_DASH_SPEED;
    } else {
        player.move_vel = move_dir * cdef.move_speed;
        if (Vec2Length(move_dir) > 0.01f) {
            if (std::fabs(move_dir.x) > std::fabs(move_dir.y)) {
                player.facing = (move_dir.x > 0.0f) ? FacingDir::Right : FacingDir::Left;
            } else {
                player.facing = (move_dir.y > 0.0f) ? FacingDir::Down : FacingDir::Up;
            }
        }
    }

    MoveWithSlidingCollision(player, player.move_vel + player.knockback_vel, dt, PLAYER_HITBOX_W, PLAYER_HITBOX_H);
    DecayKnockback(player, dt);
    SyncBoxes(player, PLAYER_HITBOX_W, PLAYER_HITBOX_H, PLAYER_HURTBOX_W, PLAYER_HURTBOX_H);

    // Regeneracao de MP com acumulador float (nunca truncar (int)(dt * rate)!)
    if (player.mp < player.max_mp) {
        player.mp_regen_accum += dt * MP_REGEN_PER_SEC;
        while (player.mp_regen_accum >= 1.0f) {
            player.mp_regen_accum -= 1.0f;
            if (player.mp < player.max_mp) player.mp++;
        }
    } else {
        player.mp_regen_accum = 0.0f;
    }

    // Cooldowns de skills
    for (SkillRuntime& sk : sim.skills) {
        if (sk.cooldown_timer > 0.0f) {
            sk.cooldown_timer = std::max(0.0f, sk.cooldown_timer - dt);
        }
    }

    // Ataque basico e 2 skills equipadas
    if (input.attack_pressed) {
        Combat::PlayerBasicAttack(sim);
    }
    for (int i = 0; i < EQUIPPED_SKILL_SLOTS; ++i) {
        if (input.skill_pressed[i]) {
            Combat::PlayerUseEquippedSkill(sim, i);
        }
    }

    // Interacao (NPCs, baus, triggers)
    if (input.interact_pressed) {
        Entity* npc = FindNearestNPC(sim, player.pos, 26.0f);
        if (npc) {
            Game::StartDialogue(sim, npc->npc.dialogue_id, npc->npc.npc_id);
            return;
        }
        for (Entity& ent : sim.entities) {
            if (!ent.active || ent.type != EntityType::Chest || ent.chest.opened) continue;
            if (Vec2Distance(ent.pos, player.pos) <= 24.0f) {
                ent.chest.opened = true;
                MarkChestOpened(sim, ent.chest.chest_id);
                Game::AddItem(sim, ent.chest.loot_item, ent.chest.loot_qty);
                Audio::PlaySFX(SFXID::ChestOpen);
                ParticleSys::SpawnBurst(sim, ent.pos, 8, GOLD, YELLOW, 0.4f, 2.0f, ParticleType::Spark, 20.0f, 55.0f);
                return;
            }
        }
    }

    // Animacao de caminhada
    if (Vec2Length(player.move_vel) > 1.0f) {
        player.anim_timer += dt * 8.0f;
        player.anim_frame = static_cast<int>(player.anim_timer) % 4;
    } else {
        player.anim_timer = 0.0f;
        player.anim_frame = 0;
    }

    // Portais (com cooldown curto para nao oscilar entre mapas)
    if (sim.portal_cooldown > 0.0f) {
        sim.portal_cooldown = std::max(0.0f, sim.portal_cooldown - dt);
    } else {
        int target_map = -1;
        Vector2 target_pos = {0.0f, 0.0f};
        if (MapSys::CheckPortals(player.hitbox, target_map, target_pos)) {
            sim.portal_cooldown = 0.35f;
            Game::LoadMap(sim, target_map, target_pos);
        }
    }
}

void UpdateNPC(Entity& npc, float dt) {
    TickCommonTimers(npc, dt);
    SyncBoxes(npc, 10.0f, 8.0f, 12.0f, 14.0f);
}

void UpdateEnemy(SimState& sim, Entity& enemy, float dt) {
    if (enemy.hp <= 0) return;
    TickCommonTimers(enemy, dt);
    enemy.enemy.ai_timer = std::max(0.0f, enemy.enemy.ai_timer - dt);

    const Data::EnemyDef& edef = Data::GetEnemyDef(enemy.enemy.enemy_type);
    Entity* player = Game::GetPlayer(sim);

    if (enemy.stun_timer > 0.0f) {
        enemy.move_vel = {0.0f, 0.0f};
    } else {
        if (enemy.enemy.ai_state == AIState::Stunned) {
            enemy.enemy.ai_state = AIState::Chase;
        }
        switch (enemy.enemy.ai_state) {
            case AIState::Idle:
            case AIState::Wander: {
                if (player && Vec2Distance(player->pos, enemy.pos) < 110.0f) {
                    enemy.enemy.ai_state = AIState::Chase;
                    break;
                }
                if (enemy.enemy.ai_timer <= 0.0f) {
                    int dir = Utils::RandomInt(0, 4);
                    if (dir == 4) {
                        enemy.move_vel = {0.0f, 0.0f};
                    } else {
                        enemy.facing = static_cast<FacingDir>(dir);
                        enemy.move_vel = FacingToVec(enemy.facing) * (edef.move_speed * 0.5f);
                    }
                    enemy.enemy.ai_timer = Utils::RandomFloat(1.2f, 2.8f);
                }
                break;
            }
            case AIState::Chase: {
                if (!player || Vec2Distance(player->pos, enemy.pos) > 165.0f) {
                    enemy.enemy.ai_state = AIState::ReturnHome;
                    break;
                }
                Vector2 diff = player->pos - enemy.pos;
                float dist = Vec2Length(diff);
                Vector2 dir = Vec2Normalized(diff);
                enemy.move_vel = dir * edef.move_speed;
                if (dist < 16.0f && enemy.enemy.ai_timer <= 0.0f) {
                    Combat::ApplyDamageToPlayer(sim, edef.base_atk, dir * 110.0f);
                    enemy.enemy.ai_timer = 1.0f;
                }
                break;
            }
            case AIState::ReturnHome: {
                Vector2 diff = enemy.enemy.home_pos - enemy.pos;
                if (Vec2Length(diff) < 8.0f) {
                    enemy.move_vel = {0.0f, 0.0f};
                    enemy.enemy.ai_state = AIState::Wander;
                } else {
                    enemy.move_vel = Vec2Normalized(diff) * edef.move_speed;
                }
                break;
            }
            default:
                enemy.move_vel = {0.0f, 0.0f};
                break;
        }
    }

    // Knockback continua atuando mesmo durante Stunned!
    MoveWithSlidingCollision(enemy, enemy.move_vel + enemy.knockback_vel, dt, 12.0f, 10.0f);
    DecayKnockback(enemy, dt);
    SyncBoxes(enemy, 12.0f, 10.0f, 14.0f, 14.0f);
}

void UpdateProjectile(SimState& sim, Entity& proj, float dt) {
    proj.proj.lifetime -= dt;
    if (proj.proj.lifetime <= 0.0f) {
        proj.active = false;
        return;
    }

    // Homing real para Faisca Arcana / ataque magico
    if (proj.proj.effect == ProjEffect::Homing) {
        Entity* target = FindNearestEnemy(sim, proj.pos, 120.0f);
        if (target) {
            float speed = Vec2Length(proj.proj.velocity);
            Vector2 desired = Vec2Normalized(target->pos - proj.pos) * speed;
            proj.proj.velocity = Vec2Normalized(Vec2Lerp(proj.proj.velocity, desired, Utils::Clamp(dt * 8.0f, 0.0f, 1.0f))) * speed;
        }
    }

    proj.pos += proj.proj.velocity * dt;
    proj.hitbox = Rectangle{proj.pos.x - 3.0f, proj.pos.y - 3.0f, 6.0f, 6.0f};

    if (MapSys::CheckCollision(proj.hitbox)) {
        ParticleSys::SpawnBurst(sim, proj.pos, 4, YELLOW, WHITE, 0.2f, 2.0f, ParticleType::Spark, 15.0f, 45.0f);
        proj.active = false;
        return;
    }

    for (Entity& ent : sim.entities) {
        if (!ent.active || ent.type != EntityType::Enemy || ent.hp <= 0) continue;
        if (RectOverlaps(proj.hitbox, ent.hurtbox)) {
            const Data::EnemyDef& edef = Data::GetEnemyDef(ent.enemy.enemy_type);
            int dmg = Combat::CalculateDamage(proj.proj.damage, edef.base_def, 100, false);
            Vector2 kb = Vec2Normalized(proj.proj.velocity) * 75.0f;
            Combat::ApplyDamageToEnemy(sim, ent, dmg, kb, false);
            proj.proj.hit_count++;
            if (proj.proj.effect != ProjEffect::Piercing || proj.proj.hit_count >= 3) {
                proj.active = false;
                return;
            }
        }
    }
}

void UpdateItemDrop(SimState& sim, Entity& drop, float dt) {
    drop.drop.lifetime -= dt;
    if (drop.drop.lifetime <= 0.0f) {
        drop.active = false;
        return;
    }

    // Pulo visual no eixo Z (nunca gravidade para o sul em top-down!)
    if (drop.drop.z_height > 0.0f || drop.drop.z_vel > 0.0f) {
        drop.drop.z_vel -= 180.0f * dt;
        drop.drop.z_height += drop.drop.z_vel * dt;
        if (drop.drop.z_height < 0.0f) {
            drop.drop.z_height = 0.0f;
            drop.drop.z_vel = 0.0f;
        }
    }
    drop.anim_timer += dt * 4.0f;
    drop.hitbox = Rectangle{drop.pos.x - 6.0f, drop.pos.y - 6.0f, 12.0f, 12.0f};

    // Coleta automatica ao encostar no jogador
    Entity* player = Game::GetPlayer(sim);
    if (player && player->active && Vec2Distance(player->pos, drop.pos) <= 14.0f) {
        if (Game::AddItem(sim, drop.drop.item_id, drop.drop.quantity)) {
            Audio::PlaySFX(SFXID::ItemGet);
            ParticleSys::SpawnBurst(sim, drop.pos, 5, LIME, WHITE, 0.25f, 2.0f, ParticleType::Spark, 15.0f, 40.0f);
            drop.active = false;
        }
    }
}

#ifndef AF_HEADLESS
void DrawEntity(const SimState& sim, const Entity& ent) {
    switch (ent.type) {
        case EntityType::Player: {
            Color c = YELLOW;
            switch (sim.player_class) {
                case PlayerClass::Swordsman: c = RED; break;
                case PlayerClass::Archer:    c = GREEN; break;
                case PlayerClass::Mage:      c = BLUE; break;
                default:                     c = YELLOW; break;
            }
            if (ent.flash_timer > 0.0f) c = WHITE;
            else if (ent.invuln_timer > 0.0f && static_cast<int>(ent.invuln_timer * 20.0f) % 2 == 0) c.a = 130;

            DrawRectangle(static_cast<int>(ent.pos.x) - 8, static_cast<int>(ent.pos.y) - 24, 16, 24, c);
            if ((ent.status_flags & STATUS_IRON_STANCE) != 0 && ent.buff_timer > 0.0f) {
                DrawRectangleLines(static_cast<int>(ent.pos.x) - 9, static_cast<int>(ent.pos.y) - 25, 18, 26, GOLD);
            }
            Vector2 dir = FacingToVec(ent.facing);
            DrawLineV(Vector2{ent.pos.x, ent.pos.y - 10.0f},
                      Vector2{ent.pos.x + dir.x * 10.0f, ent.pos.y - 10.0f + dir.y * 10.0f}, WHITE);
            break;
        }
        case EntityType::NPC: {
            DrawRectangle(static_cast<int>(ent.pos.x) - 7, static_cast<int>(ent.pos.y) - 22, 14, 22, ORANGE);
            DrawRectangleLines(static_cast<int>(ent.pos.x) - 7, static_cast<int>(ent.pos.y) - 22, 14, 22, WHITE);
            break;
        }
        case EntityType::Enemy: {
            Color c = (ent.enemy.enemy_type == EnemyType::Wolf) ? DARKPURPLE : MAROON;
            if (ent.flash_timer > 0.0f) c = WHITE;
            DrawRectangle(static_cast<int>(ent.pos.x) - 8, static_cast<int>(ent.pos.y) - 16, 16, 16, c);
            if (ent.max_hp > 0 && ent.hp < ent.max_hp) {
                float pct = static_cast<float>(ent.hp) / static_cast<float>(ent.max_hp);
                DrawRectangle(static_cast<int>(ent.pos.x) - 8, static_cast<int>(ent.pos.y) - 20, 16, 3, DARKGRAY);
                DrawRectangle(static_cast<int>(ent.pos.x) - 8, static_cast<int>(ent.pos.y) - 20,
                              static_cast<int>(16.0f * pct), 3, RED);
            }
            break;
        }
        case EntityType::Projectile: {
            Color c = (ent.proj.effect == ProjEffect::Homing) ? SKYBLUE : YELLOW;
            DrawCircle(static_cast<int>(ent.pos.x), static_cast<int>(ent.pos.y), 3.0f, c);
            break;
        }
        case EntityType::Chest: {
            Color c = ent.chest.opened ? DARKGREEN : BROWN;
            DrawRectangle(static_cast<int>(ent.pos.x) - 8, static_cast<int>(ent.pos.y) - 12, 16, 12, c);
            DrawRectangleLines(static_cast<int>(ent.pos.x) - 8, static_cast<int>(ent.pos.y) - 12, 16, 12, GOLD);
            break;
        }
        case EntityType::ItemDrop: {
            float bob = std::sin(ent.anim_timer) * 2.0f;
            int dy = static_cast<int>(ent.pos.y - ent.drop.z_height - 5.0f + bob);
            DrawCircle(static_cast<int>(ent.pos.x), dy, 4.0f, LIME);
            DrawCircleLines(static_cast<int>(ent.pos.x), dy, 4.0f, WHITE);
            break;
        }
        default:
            break;
    }
}
#endif

}  // namespace

void ClearAll(SimState& sim) {
    sim.entities.fill(Entity{});
    sim.player_index = -1;
}

void ClearNonPlayer(SimState& sim) {
    for (int i = 0; i < MAX_ENTITIES; ++i) {
        if (i == sim.player_index) continue;
        sim.entities[static_cast<size_t>(i)] = Entity{};
    }
}

Entity* Create(SimState& sim, EntityType type, Vector2 pos) {
    for (int i = 0; i < MAX_ENTITIES; ++i) {
        Entity& ent = sim.entities[static_cast<size_t>(i)];
        if (!ent.active) {
            ent = Entity{};
            ent.active = true;
            ent.uid = sim.next_entity_uid++;
            ent.type = type;
            ent.pos = pos;
            SyncBoxes(ent, PLAYER_HITBOX_W, PLAYER_HITBOX_H, PLAYER_HURTBOX_W, PLAYER_HURTBOX_H);
            return &ent;
        }
    }
    return nullptr;
}

void Destroy(SimState& sim, Entity& ent) {
    int idx = static_cast<int>(&ent - sim.entities.data());
    if (idx == sim.player_index) sim.player_index = -1;
    ent.active = false;
}

int CountActive(const SimState& sim) {
    int count = 0;
    for (const Entity& ent : sim.entities) {
        if (ent.active) count++;
    }
    return count;
}

Entity* SpawnPlayer(SimState& sim, Vector2 pos, PlayerClass cls) {
    Entity* player = Game::GetPlayer(sim);
    if (!player) {
        player = Create(sim, EntityType::Player, pos);
        if (!player) return nullptr;
        sim.player_index = static_cast<int>(player - sim.entities.data());
    } else {
        player->pos = pos;
        player->move_vel = {0.0f, 0.0f};
        player->knockback_vel = {0.0f, 0.0f};
    }

    sim.player_class = cls;
    const Data::ClassDef& cdef = Data::GetClassDef(cls);
    player->max_hp = cdef.base_hp + (sim.player_level - 1) * cdef.hp_per_level;
    player->max_mp = cdef.base_mp + (sim.player_level - 1) * cdef.mp_per_level;
    player->hp = player->max_hp;
    player->mp = player->max_mp;
    player->sprite_id = cdef.sprite_row;
    SyncBoxes(*player, PLAYER_HITBOX_W, PLAYER_HITBOX_H, PLAYER_HURTBOX_W, PLAYER_HURTBOX_H);
    Game::SyncClassSkills(sim);
    return player;
}

Entity* SpawnNPC(SimState& sim, Vector2 pos, int npc_id, int dialogue_id) {
    Entity* npc = Create(sim, EntityType::NPC, pos);
    if (!npc) return nullptr;
    npc->npc.npc_id = npc_id;
    npc->npc.dialogue_id = dialogue_id;
    npc->npc.home_pos = pos;
    npc->npc.ai_state = AIState::Idle;
    SyncBoxes(*npc, 10.0f, 8.0f, 12.0f, 14.0f);
    return npc;
}

Entity* SpawnEnemy(SimState& sim, EnemyType type, Vector2 pos) {
    Entity* enemy = Create(sim, EntityType::Enemy, pos);
    if (!enemy) return nullptr;
    const Data::EnemyDef& edef = Data::GetEnemyDef(type);
    enemy->enemy.enemy_type = type;
    enemy->enemy.ai_state = AIState::Wander;
    enemy->enemy.home_pos = pos;
    enemy->max_hp = edef.base_hp + sim.current_chapter * 5;
    enemy->hp = enemy->max_hp;
    enemy->sprite_id = edef.sprite_row;
    SyncBoxes(*enemy, 12.0f, 10.0f, 14.0f, 14.0f);
    return enemy;
}

Entity* SpawnProjectile(SimState& sim, Vector2 pos, Vector2 vel, int damage,
                        int owner_index, SkillID skill_id, ProjEffect effect) {
    Entity* proj = Create(sim, EntityType::Projectile, pos);
    if (!proj) return nullptr;
    proj->proj.velocity = vel;
    proj->proj.damage = damage;
    proj->proj.owner_index = owner_index;
    proj->proj.lifetime = 2.0f;
    proj->proj.skill_id = skill_id;
    proj->proj.effect = effect;
    proj->proj.hit_count = 0;
    proj->hitbox = Rectangle{pos.x - 3.0f, pos.y - 3.0f, 6.0f, 6.0f};
    proj->hurtbox = Rectangle{0.0f, 0.0f, 0.0f, 0.0f};
    return proj;
}

Entity* SpawnChest(SimState& sim, Vector2 pos, int chest_id, ItemID loot, uint8_t qty) {
    Entity* chest = Create(sim, EntityType::Chest, pos);
    if (!chest) return nullptr;
    chest->chest.chest_id = chest_id;
    chest->chest.loot_item = loot;
    chest->chest.loot_qty = qty;
    chest->chest.opened = IsChestOpened(sim, chest_id);
    SyncBoxes(*chest, 16.0f, 12.0f, 0.0f, 0.0f);
    return chest;
}

Entity* SpawnItemDrop(SimState& sim, Vector2 pos, ItemID item_id, uint8_t qty) {
    Entity* drop = Create(sim, EntityType::ItemDrop, pos);
    if (!drop) return nullptr;
    drop->drop.item_id = item_id;
    drop->drop.quantity = qty;
    drop->drop.lifetime = 30.0f;
    drop->drop.z_height = 0.0f;
    drop->drop.z_vel = 65.0f;
    return drop;
}

void SpawnMapEntities(SimState& sim, int map_id) {
    const Map* m = MapSys::GetByID(map_id);
    if (!m) return;
    for (const MapSpawn& sp : m->spawns) {
        switch (sp.type) {
            case EntityType::NPC:
                SpawnNPC(sim, sp.pos, sp.subtype_id, sp.dialogue_id);
                break;
            case EntityType::Enemy:
                SpawnEnemy(sim, static_cast<EnemyType>(sp.subtype_id), sp.pos);
                break;
            case EntityType::Chest:
                SpawnChest(sim, sp.pos, sp.subtype_id, ItemID::PotionSmall, 2);
                break;
            default:
                break;
        }
    }
}

Entity* FindNearestEnemy(SimState& sim, Vector2 pos, float max_dist) {
    Entity* best = nullptr;
    float best_d = max_dist;
    for (Entity& ent : sim.entities) {
        if (!ent.active || ent.type != EntityType::Enemy || ent.hp <= 0) continue;
        float d = Vec2Distance(ent.pos, pos);
        if (d < best_d) {
            best_d = d;
            best = &ent;
        }
    }
    return best;
}

Entity* FindNearestNPC(SimState& sim, Vector2 pos, float max_dist) {
    Entity* best = nullptr;
    float best_d = max_dist;
    for (Entity& ent : sim.entities) {
        if (!ent.active || ent.type != EntityType::NPC) continue;
        float d = Vec2Distance(ent.pos, pos);
        if (d < best_d) {
            best_d = d;
            best = &ent;
        }
    }
    return best;
}

void UpdateAll(SimState& sim, float dt, const InputState& input) {
    Entity* player = Game::GetPlayer(sim);
    if (player && player->active) {
        UpdatePlayer(sim, *player, dt, input);
    }

    // Se o player mudou estado (ex: abriu menu ou dialogo), interromper update do mundo
    if (sim.state != GameStateType::Playing) return;

    for (int i = 0; i < MAX_ENTITIES; ++i) {
        if (i == sim.player_index) continue;
        Entity& ent = sim.entities[static_cast<size_t>(i)];
        if (!ent.active) continue;
        switch (ent.type) {
            case EntityType::NPC:        UpdateNPC(ent, dt); break;
            case EntityType::Enemy:      UpdateEnemy(sim, ent, dt); break;
            case EntityType::Projectile: UpdateProjectile(sim, ent, dt); break;
            case EntityType::ItemDrop:   UpdateItemDrop(sim, ent, dt); break;
            default:                     break;
        }
    }
}

void DrawAllYSorted(const SimState& sim) {
#ifdef AF_HEADLESS
    (void)sim;
#else
    std::array<int, MAX_ENTITIES> order{};
    int count = 0;
    for (int i = 0; i < MAX_ENTITIES; ++i) {
        if (sim.entities[static_cast<size_t>(i)].active) {
            order[static_cast<size_t>(count++)] = i;
        }
    }
    std::sort(order.begin(), order.begin() + count, [&sim](int a, int b) {
        return sim.entities[static_cast<size_t>(a)].pos.y <
               sim.entities[static_cast<size_t>(b)].pos.y;
    });
    for (int i = 0; i < count; ++i) {
        DrawEntity(sim, sim.entities[static_cast<size_t>(order[static_cast<size_t>(i)])]);
    }
#endif
}

void DebugDrawHitboxes(const SimState& sim) {
#ifdef AF_HEADLESS
    (void)sim;
#else
    for (const Entity& ent : sim.entities) {
        if (!ent.active) continue;
        DrawRectangleLinesEx(ent.hitbox, 1.0f, RED);
        if (ent.hurtbox.width > 0.0f) {
            DrawRectangleLinesEx(ent.hurtbox, 1.0f, SKYBLUE);
        }
    }
#endif
}

}  // namespace AF::EntitySys

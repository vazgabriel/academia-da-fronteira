#include "game.hpp"
#include "audio.hpp"
#include "combat.hpp"
#include "data_tables.hpp"
#include "entity.hpp"
#include "map.hpp"
#include "particle.hpp"
#include "save.hpp"
#include "ui.hpp"
#include "utils.hpp"
#include "vec2.hpp"

#include <algorithm>
#include <cmath>

namespace AF::Game {

namespace {

void UpdateScreenShake(SimState& sim, float dt) {
    if (sim.screen_shake_intensity > 0.0f) {
        sim.screen_shake_offset.x = Utils::RandomFloat(-1.0f, 1.0f) * sim.screen_shake_intensity;
        sim.screen_shake_offset.y = Utils::RandomFloat(-1.0f, 1.0f) * sim.screen_shake_intensity;
        sim.screen_shake_intensity = std::max(0.0f, sim.screen_shake_intensity - dt * 14.0f);
    } else {
        sim.screen_shake_offset = {0.0f, 0.0f};
    }
}

void UpdateCamera(SimState& sim, float dt) {
    const Entity* player = GetPlayer(sim);
    const Map* m = MapSys::GetCurrent();
    if (!player) return;

    Vector2 target = {player->pos.x, player->pos.y - 8.0f};
    float t = Utils::Clamp(dt * CAMERA_LERP_SPEED, 0.0f, 1.0f);
    sim.camera_pos = Vec2Lerp(sim.camera_pos, target, t);

    if (m) {
        float map_w = static_cast<float>(m->width * m->tile_size);
        float map_h = static_cast<float>(m->height * m->tile_size);
        float half_w = static_cast<float>(GAME_WIDTH) * 0.5f;
        float half_h = static_cast<float>(GAME_HEIGHT) * 0.5f;

        if (map_w > GAME_WIDTH) {
            sim.camera_pos.x = Utils::Clamp(sim.camera_pos.x, half_w, map_w - half_w);
        } else {
            sim.camera_pos.x = map_w * 0.5f;
        }
        if (map_h > GAME_HEIGHT) {
            sim.camera_pos.y = Utils::Clamp(sim.camera_pos.y, half_h, map_h - half_h);
        } else {
            sim.camera_pos.y = map_h * 0.5f;
        }
    }
}

}  // namespace

void InitSim(SimState& sim) {
    sim = SimState{};
    MapSys::Init();
    ParticleSys::Init(sim);
    sim.state = GameStateType::Title;
}

void SyncClassSkills(SimState& sim) {
    for (int i = 0; i < MAX_CLASS_SKILLS; ++i) {
        SkillID sid = Data::GetClassSkillID(sim.player_class, i);
        SkillRuntime& rt = sim.skills[static_cast<size_t>(i)];
        rt.id = sid;
        rt.cooldown_timer = 0.0f;
        if (sid != SkillID::None) {
            const Data::SkillDef& def = Data::GetSkillDef(sid);
            rt.level_unlocked = def.unlock_level;
            rt.mana_cost = def.mana_cost;
            rt.cooldown = def.cooldown;
            rt.unlocked = (sim.player_level >= def.unlock_level);
        } else {
            rt.level_unlocked = 99;
            rt.mana_cost = 0;
            rt.cooldown = 1.0f;
            rt.unlocked = false;
        }
    }
}

void NewGame(SimState& sim) {
    bool keep_debug = sim.debug_mode;
    sim = SimState{};
    sim.debug_mode = keep_debug;
    sim.state = GameStateType::Playing;
    sim.current_chapter = 0;
    sim.player_class = PlayerClass::Apprentice;
    sim.player_level = 1;
    sim.player_xp = 0;
    sim.xp_to_next_level = BASE_XP_TO_LEVEL;
    sim.gold = 50;

    AddItem(sim, ItemID::PotionSmall, 3);
    AddItem(sim, ItemID::WoodenSword, 1);
    AddItem(sim, ItemID::ClothArmor, 1);
    sim.equipped_weapon = ItemID::WoodenSword;
    sim.equipped_armor = ItemID::ClothArmor;

    LoadMap(sim, 0, Vector2{15.0f * TILE_SIZE, 14.0f * TILE_SIZE});
}

Entity* GetPlayer(SimState& sim) {
    if (sim.player_index < 0 || sim.player_index >= MAX_ENTITIES) return nullptr;
    Entity& ent = sim.entities[static_cast<size_t>(sim.player_index)];
    return (ent.active && ent.type == EntityType::Player) ? &ent : nullptr;
}

const Entity* GetPlayer(const SimState& sim) {
    if (sim.player_index < 0 || sim.player_index >= MAX_ENTITIES) return nullptr;
    const Entity& ent = sim.entities[static_cast<size_t>(sim.player_index)];
    return (ent.active && ent.type == EntityType::Player) ? &ent : nullptr;
}

void SwitchClass(SimState& sim, PlayerClass new_class) {
    Entity* player = GetPlayer(sim);
    Vector2 pos = player ? player->pos : Vector2{15.0f * TILE_SIZE, 14.0f * TILE_SIZE};
    EntitySys::SpawnPlayer(sim, pos, new_class);
}

void ChangeState(SimState& sim, GameStateType new_state) {
    sim.state = new_state;
    if (new_state == GameStateType::Menu) {
        sim.menu.active = true;
        sim.menu.current_tab = MenuTab::Items;
        sim.menu.selected_index = 0;
    } else if (new_state == GameStateType::Playing) {
        sim.menu.active = false;
        sim.dialog.active = false;
    } else if (new_state == GameStateType::Dialog) {
        sim.dialog.active = true;
    }
}

bool LoadMap(SimState& sim, int map_id, Vector2 spawn_pos) {
    if (!MapSys::SetCurrent(map_id)) return false;
    sim.current_map_id = map_id;

    EntitySys::ClearNonPlayer(sim);
    ParticleSys::Init(sim);
    sim.damage_numbers.fill(DamageNumber{});

    Entity* player = GetPlayer(sim);
    if (!player) {
        EntitySys::SpawnPlayer(sim, spawn_pos, sim.player_class);
    } else {
        player->pos = spawn_pos;
        player->move_vel = {0.0f, 0.0f};
        player->knockback_vel = {0.0f, 0.0f};
        player->hitbox = Rectangle{spawn_pos.x - PLAYER_HITBOX_W * 0.5f,
                                   spawn_pos.y - PLAYER_HITBOX_H,
                                   PLAYER_HITBOX_W, PLAYER_HITBOX_H};
    }

    EntitySys::SpawnMapEntities(sim, map_id);
    sim.camera_pos = spawn_pos;

    const Map* m = MapSys::GetCurrent();
    if (m) Audio::PlayMusic(m->music);
    return true;
}

void AddXP(SimState& sim, int amount) {
    if (amount <= 0 || sim.player_class == PlayerClass::Apprentice) return;
    sim.player_xp += amount;

    while (sim.player_xp >= sim.xp_to_next_level && sim.player_level < MAX_LEVEL) {
        sim.player_xp -= sim.xp_to_next_level;
        sim.player_level++;
        sim.xp_to_next_level = static_cast<int>(static_cast<float>(sim.xp_to_next_level) * XP_MULTIPLIER_PER_LEVEL);

        Entity* player = GetPlayer(sim);
        const Data::ClassDef& cdef = Data::GetClassDef(sim.player_class);
        if (player) {
            player->max_hp = cdef.base_hp + (sim.player_level - 1) * cdef.hp_per_level;
            player->max_mp = cdef.base_mp + (sim.player_level - 1) * cdef.mp_per_level;
            player->hp = player->max_hp;
            player->mp = player->max_mp;
            ParticleSys::SpawnBurst(sim, player->pos, 14, GOLD, WHITE, 0.6f, 3.0f, ParticleType::LevelUp, 30.0f, 85.0f);
        }
        SyncClassSkills(sim);
        Audio::PlaySFX(SFXID::LevelUp);
    }
}

void AddGold(SimState& sim, int amount) {
    sim.gold = Utils::ClampInt(sim.gold + amount, 0, 999999);
}

bool AddItem(SimState& sim, ItemID id, int quantity) {
    if (id == ItemID::None || quantity <= 0) return false;

    for (InventorySlot& slot : sim.inventory) {
        if (slot.id == id && slot.quantity < MAX_STACK) {
            int space = MAX_STACK - slot.quantity;
            int add = std::min(quantity, space);
            slot.quantity = static_cast<uint8_t>(slot.quantity + add);
            quantity -= add;
            if (quantity == 0) return true;
        }
    }
    for (InventorySlot& slot : sim.inventory) {
        if (slot.id == ItemID::None) {
            int add = std::min(quantity, MAX_STACK);
            slot.id = id;
            slot.quantity = static_cast<uint8_t>(add);
            quantity -= add;
            if (quantity == 0) return true;
        }
    }
    return false;
}

bool RemoveItem(SimState& sim, ItemID id, int quantity) {
    if (id == ItemID::None || quantity <= 0) return false;
    if (CountItem(sim, id) < quantity) return false;

    for (int i = INV_SLOTS - 1; i >= 0; --i) {
        InventorySlot& slot = sim.inventory[static_cast<size_t>(i)];
        if (slot.id == id) {
            int rem = std::min(quantity, static_cast<int>(slot.quantity));
            slot.quantity = static_cast<uint8_t>(slot.quantity - rem);
            quantity -= rem;
            if (slot.quantity == 0) slot.id = ItemID::None;
            if (quantity == 0) return true;
        }
    }
    return true;
}

int CountItem(const SimState& sim, ItemID id) {
    int total = 0;
    for (const InventorySlot& slot : sim.inventory) {
        if (slot.id == id) total += slot.quantity;
    }
    return total;
}

bool UseInventorySlot(SimState& sim, int slot_index) {
    if (slot_index < 0 || slot_index >= INV_SLOTS) return false;
    InventorySlot& slot = sim.inventory[static_cast<size_t>(slot_index)];
    if (slot.id == ItemID::None || slot.quantity == 0) return false;

    Entity* player = GetPlayer(sim);
    if (!player) return false;

    const Data::ItemDef& def = Data::GetItemDef(slot.id);
    if (def.heal_hp > 0 && player->hp < player->max_hp) {
        player->hp = std::min(player->max_hp, player->hp + def.heal_hp);
        Combat::SpawnDamageNumber(sim, Vector2{player->pos.x, player->pos.y - 18.0f}, def.heal_hp, false, true);
        Audio::PlaySFX(SFXID::Heal);
        return RemoveItem(sim, slot.id, 1);
    }
    if (def.heal_mp > 0 && player->mp < player->max_mp) {
        player->mp = std::min(player->max_mp, player->mp + def.heal_mp);
        Audio::PlaySFX(SFXID::ManaRestore);
        return RemoveItem(sim, slot.id, 1);
    }
    return false;
}

void SetFlag(SimState& sim, int flag_id, bool value) {
    if (flag_id < 0 || flag_id >= MAX_STORY_FLAGS) return;
    sim.story_flags[static_cast<size_t>(flag_id)] = value ? 1u : 0u;
}

bool GetFlag(const SimState& sim, int flag_id) {
    if (flag_id < 0 || flag_id >= MAX_STORY_FLAGS) return false;
    return sim.story_flags[static_cast<size_t>(flag_id)] != 0;
}

void StartDialogueLines(SimState& sim, const std::vector<std::string>& lines, int speaker_id) {
    if (lines.empty()) return;
    sim.dialog.active = true;
    sim.dialog.speaker_id = speaker_id;
    sim.dialog.lines = lines;
    sim.dialog.current_line = 0;
    sim.dialog.typewriter_timer = 0.0f;
    sim.dialog.typewriter_char = 0;
    sim.dialog.waiting_input = false;
    sim.dialog.choices.clear();
    sim.dialog.choice_callbacks.clear();
    sim.dialog.selected_choice = 0;
    ChangeState(sim, GameStateType::Dialog);
}

void StartDialogue(SimState& sim, int dialogue_id, int speaker_id) {
    std::vector<std::string> lines;
    if (dialogue_id == 100) {
        lines.push_back("Bem-vindo a Guarnicao de Oakhaven, recruta!");
        lines.push_back("O Portao Norte leva a Trilha do Musgo. Cuidado la fora.");
    } else {
        lines.push_back("A nevoa do bosque anda agitada hoje...");
    }
    StartDialogueLines(sim, lines, speaker_id);
}

void Update(SimState& sim, float dt, const InputState& input) {
    if (input.debug_toggle) {
        sim.debug_mode = !sim.debug_mode;
    }

    sim.ui_blink_timer += dt;
    UpdateScreenShake(sim, dt);
    Audio::Update(dt);

    if (sim.hitstop_timer > 0.0f) {
        sim.hitstop_timer = std::max(0.0f, sim.hitstop_timer - dt);
        return;
    }

    ParticleSys::UpdateAll(sim, dt);
    Combat::UpdateDamageNumbers(sim, dt);

    switch (sim.state) {
        case GameStateType::Title:
            UI::UpdateTitle(sim, input);
            break;
        case GameStateType::Playing:
            EntitySys::UpdateAll(sim, dt, input);
            UpdateCamera(sim, dt);
            sim.playtime_seconds += dt;
            break;
        case GameStateType::Dialog:
            UI::UpdateDialog(sim, dt, input);
            break;
        case GameStateType::Menu:
            UI::UpdateMenu(sim, input);
            break;
        case GameStateType::GameOver:
            UI::UpdateGameOver(sim, input);
            break;
        default:
            break;
    }
}

}  // namespace AF::Game

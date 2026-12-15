#pragma once

#include "types.hpp"

namespace AF::Data {

struct ClassDef {
    const char* name;
    int base_hp;
    int base_mp;
    float move_speed;
    int base_atk;
    int base_def;
    int hp_per_level;
    int mp_per_level;
    int atk_per_level;
    int def_per_level;
    int sprite_row;
};

struct SkillDef {
    SkillID id;
    PlayerClass owner_class;
    int unlock_level;
    const char* name;
    const char* desc;
    int mana_cost;
    float cooldown;
    int damage_mult;  // % do ATK
    float range;
    float radius;
    float duration;
};

struct ItemDef {
    ItemID id;
    const char* name;
    const char* desc;
    ItemRarity rarity;
    int heal_hp;
    int heal_mp;
    int atk_bonus;
    int def_bonus;
};

struct EnemyDef {
    EnemyType type;
    const char* name;
    int base_hp;
    int base_atk;
    int base_def;
    float move_speed;
    int xp_reward;
    int gold_reward;
    int sprite_row;
};

const ClassDef& GetClassDef(PlayerClass cls);
const SkillDef& GetSkillDef(SkillID id);
SkillID GetClassSkillID(PlayerClass cls, int slot_index);
const ItemDef& GetItemDef(ItemID id);
const EnemyDef& GetEnemyDef(EnemyType type);
const char* GetChapterName(int chapter);
const char* GetNPCName(int npc_id);

}  // namespace AF::Data

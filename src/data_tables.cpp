#include "data_tables.hpp"

#include <array>

namespace AF::Data {

namespace {

constexpr std::array<ClassDef, static_cast<size_t>(PlayerClass::Count)> kClasses = {{
    {"Aprendiz",   35, 12, 56.0f, 5, 2, 5, 2, 1, 0, 0},
    {"Espadachim", 50, 18, 60.0f, 9, 4, 8, 3, 2, 1, 1},
    {"Arqueiro",   40, 22, 70.0f, 7, 2, 6, 4, 2, 1, 2},
    {"Mago",       30, 50, 56.0f, 8, 1, 4, 10, 2, 0, 3},
}};

constexpr std::array<SkillDef, static_cast<size_t>(SkillID::Count)> kSkills = {{
    // Espadachim (0..3)
    {SkillID::SwordsmanCircular,   PlayerClass::Swordsman, 2,  "Golpe Circular",   "Dano em area ao redor",        8,  3.0f, 110, 0.0f,  40.0f, 0.0f},
    {SkillID::SwordsmanIronStance, PlayerClass::Swordsman, 4,  "Postura de Ferro", "Reduz dano recebido (50%)",   12, 10.0f,   0, 0.0f,   0.0f, 3.0f},
    {SkillID::SwordsmanCharge,     PlayerClass::Swordsman, 7,  "Investida",        "Avanco rapido que atordoa",   12,  6.0f, 120, 96.0f, 16.0f, 1.5f},
    {SkillID::SwordsmanMoonBlade,  PlayerClass::Swordsman, 10, "Lamina Lunar",     "Onda cortante a distancia",   18,  8.0f, 150, 140.0f, 0.0f, 0.0f},
    // Arqueiro (4..7)
    {SkillID::ArcherTripleShot,    PlayerClass::Archer,    2,  "Disparo Triplo",   "Leque de 3 flechas",          10,  4.0f,  75, 140.0f, 0.0f, 0.0f},
    {SkillID::ArcherAgileStep,     PlayerClass::Archer,    4,  "Passo Agil",       "Esquiva rapida para tras",     8,  4.5f,   0, 0.0f,   0.0f, 0.35f},
    {SkillID::ArcherVineTrap,      PlayerClass::Archer,    7,  "Armadilha Vinhas", "Imobiliza inimigos",          14,  9.0f,  30, 60.0f, 32.0f, 3.0f},
    {SkillID::ArcherPiercingArrow, PlayerClass::Archer,    10, "Flecha Perfurante","Atravessa alvos em linha",    16,  7.0f, 130, 180.0f, 0.0f, 0.0f},
    // Mago (8..11)
    {SkillID::MageArcaneSpark,     PlayerClass::Mage,      2,  "Faisca Arcana",    "Projetil teleguiado rapido",   6,  2.0f,  85, 150.0f, 0.0f, 0.0f},
    {SkillID::MageShockwave,       PlayerClass::Mage,      4,  "Onda de Choque",   "Empurra inimigos proximos",   12,  5.5f,  60, 0.0f,  56.0f, 0.5f},
    {SkillID::MageIcePrison,       PlayerClass::Mage,      7,  "Prisao Gelida",    "Congela alvo por 3s",         18, 11.0f,  50, 120.0f, 0.0f, 3.0f},
    {SkillID::MageStarfall,        PlayerClass::Mage,      10, "Tempestade Estelar","Explosao em area ampla",      28, 14.0f, 180, 0.0f,  72.0f, 0.0f},
}};

constexpr std::array<EnemyDef, static_cast<size_t>(EnemyType::Count)> kEnemies = {{
    {EnemyType::Slime,     "Slime da Floresta", 18,  4, 1, 28.0f, 12,  3, 18},
    {EnemyType::Wolf,      "Lobo Corrompido",   28,  7, 2, 48.0f, 20,  6, 19},
    {EnemyType::Bat,       "Morcego Sombrio",   14,  5, 1, 62.0f, 14,  4, 20},
    {EnemyType::Skeleton,  "Esqueleto Mina",    34,  9, 3, 38.0f, 26,  8, 21},
    {EnemyType::Golem,     "Golem de Ferro",    55, 12, 5, 24.0f, 40, 14, 22},
    {EnemyType::Amphibian, "Guardiao Anfibio",  90, 13, 4, 42.0f, 80, 35, 23},
    {EnemyType::Automaton, "Automato Antigo",  120, 16, 6, 36.0f, 110, 50, 24},
    {EnemyType::BossCore,  "Nucleo Prateado",  220, 20, 7, 22.0f, 250, 100, 25},
}};

constexpr ItemDef kDefaultItem = {ItemID::None, "Vazio", "Slot vazio.", ItemRarity::Common, 0, 0, 0, 0};

constexpr std::array<ItemDef, 14> kItems = {{
    {ItemID::PotionSmall,   "Pocao Pequena",    "Recupera 30 HP.",        ItemRarity::Common,   30, 0, 0, 0},
    {ItemID::PotionMedium,  "Pocao Media",      "Recupera 60 HP.",        ItemRarity::Uncommon, 60, 0, 0, 0},
    {ItemID::PotionLarge,   "Pocao Grande",     "Recupera 120 HP.",       ItemRarity::Rare,    120, 0, 0, 0},
    {ItemID::ManaSmall,     "Pocao Mana Peq.",  "Recupera 20 MP.",        ItemRarity::Common,    0, 20, 0, 0},
    {ItemID::ManaMedium,    "Pocao Mana Med.",  "Recupera 40 MP.",        ItemRarity::Uncommon,  0, 40, 0, 0},
    {ItemID::HerbGreen,     "Erva Verde",       "Erva curativa da horta.",ItemRarity::Common,   10, 0, 0, 0},
    {ItemID::HerbBlue,      "Erva Azul",        "Erva de mana da horta.", ItemRarity::Common,    0, 10, 0, 0},
    {ItemID::IronOre,       "Minerio de Ferro", "Material para a forja.", ItemRarity::Common,    0, 0, 0, 0},
    {ItemID::WoodenSword,   "Bastao / Espada",  "Arma inicial (+2 ATK).", ItemRarity::Common,    0, 0, 2, 0},
    {ItemID::IronSword,     "Espada de Ferro",  "Lamina da guarda (+5).", ItemRarity::Uncommon,  0, 0, 5, 0},
    {ItemID::YewBow,        "Arco de Teixo",    "Arco preciso (+4 ATK).", ItemRarity::Uncommon,  0, 0, 4, 0},
    {ItemID::ApprenticeStaff,"Tomo Rachado",    "Foco arcano (+4 ATK).",  ItemRarity::Uncommon,  0, 0, 4, 0},
    {ItemID::ClothArmor,    "Tunica de Recruta","Defesa leve (+1 DEF).",  ItemRarity::Common,    0, 0, 0, 1},
    {ItemID::LeatherArmor,  "Armadura de Couro","Protecao media (+3).",   ItemRarity::Uncommon,  0, 0, 0, 3},
}};

constexpr std::array<const char*, 6> kChapterNames = {
    "Prologo", "Cap. 1", "Cap. 2", "Cap. 3", "Cap. 4", "Cap. 5"
};

constexpr std::array<const char*, 14> kNPCNames = {
    "Comandante Vane", "Cacadora Lyra", "Mestre Alaric", "Ferreira Bruna",
    "Carpinteiro Tomas", "Dona Marta", "Guarda Henrique", "Guarda Clara",
    "Jovem Leo", "Velho Breno", "Mercadora Sofia", "Herbalista Helena",
    "Lenhador Caio", "Menina Nina"
};

}  // namespace

const ClassDef& GetClassDef(PlayerClass cls) {
    int idx = static_cast<int>(cls);
    if (idx < 0 || idx >= static_cast<int>(kClasses.size())) {
        return kClasses[0];
    }
    return kClasses[static_cast<size_t>(idx)];
}

const SkillDef& GetSkillDef(SkillID id) {
    int idx = static_cast<int>(id);
    if (idx < 0 || idx >= static_cast<int>(kSkills.size())) {
        return kSkills[0];
    }
    return kSkills[static_cast<size_t>(idx)];
}

SkillID GetClassSkillID(PlayerClass cls, int slot_index) {
    if (slot_index < 0 || slot_index >= MAX_CLASS_SKILLS) return SkillID::None;
    switch (cls) {
        case PlayerClass::Swordsman: return static_cast<SkillID>(slot_index);
        case PlayerClass::Archer:    return static_cast<SkillID>(4 + slot_index);
        case PlayerClass::Mage:      return static_cast<SkillID>(8 + slot_index);
        default:                     return SkillID::None;
    }
}

const ItemDef& GetItemDef(ItemID id) {
    for (const ItemDef& def : kItems) {
        if (def.id == id) return def;
    }
    return kDefaultItem;
}

const EnemyDef& GetEnemyDef(EnemyType type) {
    int idx = static_cast<int>(type);
    if (idx < 0 || idx >= static_cast<int>(kEnemies.size())) {
        return kEnemies[0];
    }
    return kEnemies[static_cast<size_t>(idx)];
}

const char* GetChapterName(int chapter) {
    if (chapter < 0 || chapter >= static_cast<int>(kChapterNames.size())) {
        return "Cap. ?";
    }
    return kChapterNames[static_cast<size_t>(chapter)];
}

const char* GetNPCName(int npc_id) {
    if (npc_id < 0 || npc_id >= static_cast<int>(kNPCNames.size())) {
        return "Morador";
    }
    return kNPCNames[static_cast<size_t>(npc_id)];
}

}  // namespace AF::Data

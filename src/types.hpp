#pragma once

#include "config.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

#include "raylib.h"

namespace AF {

enum class GameStateType : uint8_t {
    Title = 0,
    Playing,
    Dialog,
    Menu,
    Cutscene,
    GameOver,
    Credits
};

enum class PlayerClass : uint8_t {
    Apprentice = 0,
    Swordsman,
    Archer,
    Mage,
    Count
};

enum class EntityType : uint8_t {
    None = 0,
    Player,
    NPC,
    Enemy,
    Projectile,
    Chest,
    ItemDrop
};

enum class FacingDir : uint8_t {
    Down = 0,
    Up,
    Left,
    Right
};

enum class MapLayer : int {
    Ground = 0,
    Objects = 1,
    Overhead = 2
};

enum class EnemyType : uint8_t {
    Slime = 0,
    Wolf,
    Bat,
    Skeleton,
    Golem,
    Amphibian,
    Automaton,
    BossCore,
    Count
};

enum class AIState : uint8_t {
    Idle = 0,
    Wander,
    Chase,
    Attack,
    ReturnHome,
    Stunned,
    Dead
};

enum class SkillID : int8_t {
    None = -1,
    SwordsmanCircular = 0,
    SwordsmanIronStance = 1,
    SwordsmanCharge = 2,
    SwordsmanMoonBlade = 3,
    ArcherTripleShot = 4,
    ArcherAgileStep = 5,
    ArcherVineTrap = 6,
    ArcherPiercingArrow = 7,
    MageArcaneSpark = 8,
    MageShockwave = 9,
    MageIcePrison = 10,
    MageStarfall = 11,
    Count = 12
};

enum class ProjEffect : uint8_t {
    Normal = 0,
    Homing,
    Piercing
};

enum class ItemID : uint16_t {
    None = 0,
    // Consumiveis
    PotionSmall,
    PotionMedium,
    PotionLarge,
    ManaSmall,
    ManaMedium,
    ManaLarge,
    HerbGreen,
    HerbBlue,
    HerbRed,
    HerbYellow,
    HerbPurple,
    HerbWhite,
    // Chaves
    KeyCopper,
    KeySilver,
    KeyGold,
    KeyPillar,
    // Materiais
    IronOre,
    SilverOre,
    Moonstone,
    CorruptedEssence,
    AncientGear,
    // Equipamentos
    WoodenSword,
    IronSword,
    SteelSword,
    SilverSword,
    MoonlightBlade,
    WoodenBow,
    OakBow,
    YewBow,
    ElvenBow,
    PiercingBow,
    WoodenStaff,
    ApprenticeStaff,
    MageStaff,
    ArchmageStaff,
    StarfallTome,
    ClothArmor,
    LeatherArmor,
    Chainmail,
    PlateArmor,
    DragonscaleArmor,
    Count
};

enum class ItemRarity : uint8_t {
    Common = 0,
    Uncommon,
    Rare,
    Epic,
    Legendary
};

enum class MenuTab : int {
    Items = 0,
    Equip,
    Skills,
    Save,
    Config
};

enum class ParticleType : uint8_t {
    Leaf = 0,
    Spark,
    Dust,
    HitSpark,
    Heal,
    Mana,
    LevelUp,
    Death,
    MagicCast,
    Count
};

enum class MusicID : int8_t {
    None = -1,
    Title = 0,
    Oakhaven,
    Forest,
    Swamp,
    Mines,
    Siege,
    Sanctuary,
    Boss,
    Victory,
    GameOver,
    Count
};

enum class SFXID : int8_t {
    None = -1,
    Cursor = 0,
    Confirm,
    Cancel,
    TextBeep,
    SwordSwing,
    ArrowShoot,
    MagicShoot,
    HitEnemy,
    HitPlayer,
    EnemyDeath,
    LevelUp,
    ItemGet,
    ChestOpen,
    DoorOpen,
    Dash,
    Heal,
    ManaRestore,
    Save,
    Load,
    Count
};

// Snapshot de input capturado 1x por frame de video (seguro com fixed timestep)
struct InputState {
    float move_x = 0.0f;
    float move_y = 0.0f;
    bool attack_pressed = false;
    bool interact_pressed = false;
    bool cancel_pressed = false;
    bool skill_pressed[EQUIPPED_SKILL_SLOTS] = {false, false};
    bool menu_prev_pressed = false;
    bool menu_next_pressed = false;
    bool nav_up = false;
    bool nav_down = false;
    bool nav_left = false;
    bool nav_right = false;
    bool debug_toggle = false;
    int debug_class_switch = 0;  // 0=nenhum, 1..4
};

inline void ClearInputEdgeTriggers(InputState& in) {
    in.attack_pressed = false;
    in.interact_pressed = false;
    in.cancel_pressed = false;
    in.skill_pressed[0] = false;
    in.skill_pressed[1] = false;
    in.menu_prev_pressed = false;
    in.menu_next_pressed = false;
    in.nav_up = false;
    in.nav_down = false;
    in.nav_left = false;
    in.nav_right = false;
    in.debug_toggle = false;
    in.debug_class_switch = 0;
}

struct InventorySlot {
    ItemID id;
    uint8_t quantity;
    uint8_t pad;
};

struct SkillRuntime {
    SkillID id = SkillID::None;
    int level_unlocked = 2;
    int mana_cost = 0;
    float cooldown = 1.0f;
    float cooldown_timer = 0.0f;
    bool unlocked = false;
};

struct ProjectileData {
    Vector2 velocity = {0.0f, 0.0f};
    int damage = 0;
    int owner_index = -1;
    float lifetime = 0.0f;
    SkillID skill_id = SkillID::None;
    ProjEffect effect = ProjEffect::Normal;
    int hit_count = 0;
};

struct EnemyData {
    EnemyType enemy_type = EnemyType::Slime;
    AIState ai_state = AIState::Idle;
    float ai_timer = 0.0f;
    Vector2 home_pos = {0.0f, 0.0f};
};

struct NPCData {
    int npc_id = 0;
    int dialogue_id = 0;
    AIState ai_state = AIState::Idle;
    float ai_timer = 0.0f;
    Vector2 home_pos = {0.0f, 0.0f};
};

struct ChestData {
    int chest_id = 0;
    ItemID loot_item = ItemID::PotionSmall;
    uint8_t loot_qty = 1;
    bool opened = false;
};

struct DropData {
    ItemID item_id = ItemID::None;
    uint8_t quantity = 1;
    float lifetime = 30.0f;
    float z_height = 0.0f;
    float z_vel = 0.0f;
};

struct Entity {
    bool active = false;
    uint16_t uid = 0;
    EntityType type = EntityType::None;

    Vector2 pos = {0.0f, 0.0f};           // Posicao dos pes no mundo
    Vector2 move_vel = {0.0f, 0.0f};      // Velocidade intencional
    Vector2 knockback_vel = {0.0f, 0.0f}; // Impulso externo com decaimento
    Rectangle hitbox = {0.0f, 0.0f, 0.0f, 0.0f};
    Rectangle hurtbox = {0.0f, 0.0f, 0.0f, 0.0f};

    int hp = 0;
    int max_hp = 0;
    int mp = 0;
    int max_mp = 0;
    float mp_regen_accum = 0.0f;

    int sprite_id = 0;
    int anim_frame = 0;
    float anim_timer = 0.0f;
    FacingDir facing = FacingDir::Down;

    // Timers dedicados (nunca compartilhados!)
    float invuln_timer = 0.0f;
    float flash_timer = 0.0f;
    float stun_timer = 0.0f;
    float attack_timer = 0.0f;
    float dash_timer = 0.0f;
    Vector2 dash_dir = {0.0f, 0.0f};
    float buff_timer = 0.0f;
    uint32_t status_flags = STATUS_NONE;

    ProjectileData proj{};
    EnemyData enemy{};
    NPCData npc{};
    ChestData chest{};
    DropData drop{};
};

struct Portal {
    Rectangle bounds = {0.0f, 0.0f, 0.0f, 0.0f};
    int target_map_id = 0;
    Vector2 target_pos = {0.0f, 0.0f};
};

struct MapTrigger {
    Rectangle bounds = {0.0f, 0.0f, 0.0f, 0.0f};
    int trigger_id = 0;
};

struct MapSpawn {
    Vector2 pos = {0.0f, 0.0f};
    EntityType type = EntityType::None;
    int subtype_id = 0;  // npc_id ou EnemyType ou chest_id
    int dialogue_id = 0;
};

struct Map {
    int id = -1;
    int width = 0;
    int height = 0;
    int tile_size = TILE_SIZE;
    std::string name;
    MusicID music = MusicID::Oakhaven;
    std::vector<uint16_t> tiles;     // [layer * w * h + y * w + x]
    std::vector<uint8_t> collision;  // [y * w + x]
    std::vector<Portal> portals;
    std::vector<MapTrigger> triggers;
    std::vector<MapSpawn> spawns;
};

struct DialogBox {
    bool active = false;
    int speaker_id = -1;
    std::vector<std::string> lines;
    int current_line = 0;
    float typewriter_timer = 0.0f;
    int typewriter_char = 0;
    bool waiting_input = false;
    std::vector<std::string> choices;
    std::vector<int> choice_callbacks;
    int selected_choice = 0;
};

struct MenuState {
    bool active = false;
    MenuTab current_tab = MenuTab::Items;
    int selected_index = 0;
    int title_index = 0;
};

struct Particle {
    bool active = false;
    Vector2 pos = {0.0f, 0.0f};
    Vector2 vel = {0.0f, 0.0f};
    Color start_color = WHITE;
    Color end_color = WHITE;
    float life = 0.0f;
    float max_life = 1.0f;
    float size = 2.0f;
    float rotation = 0.0f;
    ParticleType type = ParticleType::Spark;
};

struct DamageNumber {
    bool active = false;
    Vector2 pos = {0.0f, 0.0f};
    Vector2 vel = {0.0f, 0.0f};
    int value = 0;
    bool is_critical = false;
    bool is_heal = false;
    float life = 0.0f;
    float max_life = 1.0f;
    Color color = RED;
};

// Struct POD trivial exclusivamente para persistencia em disco (< 4 KB garantido)
struct SaveData {
    uint32_t magic;
    uint32_t version;
    uint8_t current_chapter;
    uint8_t player_class;
    uint8_t player_level;
    uint8_t player_facing;
    int32_t player_xp;
    int32_t xp_to_next_level;
    int32_t gold;
    int32_t player_hp;
    int32_t player_mp;
    uint16_t current_map_id;
    uint16_t equipped_weapon;
    uint16_t equipped_armor;
    uint16_t equipped_accessory;
    float player_x;
    float player_y;
    int8_t equipped_skills[EQUIPPED_SKILL_SLOTS];
    uint8_t pad0[2];
    InventorySlot inventory[INV_SLOTS];
    uint8_t story_flags[MAX_STORY_FLAGS];
    uint8_t npc_affinity[MAX_NPCS];
    uint8_t opened_chests[MAX_OPENED_CHEST_BYTES];
    uint8_t herb_stage[HERB_GARDEN_PLOTS];
    uint8_t herb_type[HERB_GARDEN_PLOTS];
    float playtime_seconds;
    uint32_t checksum;
};

static_assert(std::is_trivial_v<SaveData>, "SaveData deve ser POD trivial para memset/CRC deterministico");
static_assert(sizeof(SaveData) < 4096, "SaveData deve ser menor que 4 KB (GDD)");

struct SaveSlotInfo {
    bool exists = false;
    bool valid = false;
    int chapter = 0;
    int level = 0;
    PlayerClass player_class = PlayerClass::Apprentice;
    float playtime_seconds = 0.0f;
};

// Estado de simulacao em execucao (separado de SaveData e de janela/GPU)
struct SimState {
    GameStateType state = GameStateType::Title;
    bool should_quit = false;
    bool debug_mode = false;

    int current_chapter = 0;
    PlayerClass player_class = PlayerClass::Apprentice;
    int player_level = 1;
    int player_xp = 0;
    int xp_to_next_level = BASE_XP_TO_LEVEL;
    int gold = 0;
    int current_map_id = 0;
    Vector2 camera_pos = {160.0f, 100.0f};
    float portal_cooldown = 0.0f;

    std::array<Entity, MAX_ENTITIES> entities{};
    int player_index = -1;
    uint16_t next_entity_uid = 1;

    std::array<InventorySlot, INV_SLOTS> inventory{};
    ItemID equipped_weapon = ItemID::None;
    ItemID equipped_armor = ItemID::None;
    ItemID equipped_accessory = ItemID::None;
    std::array<SkillRuntime, MAX_CLASS_SKILLS> skills{};
    std::array<int, EQUIPPED_SKILL_SLOTS> equipped_skills = {0, 1};

    std::array<uint8_t, MAX_STORY_FLAGS> story_flags{};
    std::array<uint8_t, MAX_NPCS> npc_affinity{};
    std::array<uint8_t, MAX_OPENED_CHEST_BYTES> opened_chests{};
    std::array<uint8_t, HERB_GARDEN_PLOTS> herb_stage{};
    std::array<uint8_t, HERB_GARDEN_PLOTS> herb_type{};

    DialogBox dialog{};
    MenuState menu{};
    std::array<Particle, MAX_PARTICLES> particles{};
    std::array<DamageNumber, MAX_DAMAGE_NUMBERS> damage_numbers{};

    float hitstop_timer = 0.0f;
    float screen_shake_intensity = 0.0f;
    Vector2 screen_shake_offset = {0.0f, 0.0f};
    float playtime_seconds = 0.0f;
    float ui_blink_timer = 0.0f;
};

}  // namespace AF

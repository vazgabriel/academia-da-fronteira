#pragma once

#include <cstdint>

namespace AF {

// Versao
constexpr int GAME_VERSION_MAJOR = 1;
constexpr int GAME_VERSION_MINOR = 0;
constexpr int GAME_VERSION_PATCH = 0;
constexpr const char* GAME_VERSION_STRING = "1.0.0";

// Janela e Render (320x180 com escala inteira 16:9)
constexpr const char* WINDOW_TITLE = "A Academia da Fronteira";
constexpr int GAME_WIDTH = 320;
constexpr int GAME_HEIGHT = 180;
constexpr int DEFAULT_RENDER_SCALE = 4;
constexpr int TARGET_FPS = 60;
constexpr float FIXED_DT = 1.0f / static_cast<float>(TARGET_FPS);
constexpr float MAX_FRAME_TIME = 0.25f;

// Tiles
constexpr int TILE_SIZE = 16;
constexpr int HALF_TILE = 8;

// Jogador
constexpr float PLAYER_DASH_SPEED = 180.0f;
constexpr float PLAYER_DASH_DURATION = 0.20f;
constexpr float PLAYER_INVULN_TIME = 0.80f;
constexpr float PLAYER_HITBOX_W = 10.0f;
constexpr float PLAYER_HITBOX_H = 8.0f;
constexpr float PLAYER_HURTBOX_W = 12.0f;
constexpr float PLAYER_HURTBOX_H = 14.0f;
constexpr float MP_REGEN_PER_SEC = 2.0f;

// Combate
constexpr float HITSTOP_TIME = 0.04f;
constexpr float HIT_FLASH_TIME = 0.12f;
constexpr float KNOCKBACK_DECAY = 10.0f;
constexpr float CRITICAL_MULTIPLIER = 1.5f;

// Progressao
constexpr int BASE_XP_TO_LEVEL = 100;
constexpr float XP_MULTIPLIER_PER_LEVEL = 1.5f;
constexpr int MAX_LEVEL = 10;

// Limites fixos (zero alocacao em gameplay)
constexpr int MAX_ENTITIES = 256;
constexpr int MAX_PARTICLES = 128;
constexpr int MAX_DAMAGE_NUMBERS = 32;
constexpr int MAX_STORY_FLAGS = 512;
constexpr int MAX_NPCS = 16;
constexpr int NPC_MAX_AFFINITY = 3;
constexpr int INV_SLOTS = 32;
constexpr int MAX_STACK = 99;
constexpr int MAX_CLASS_SKILLS = 4;
constexpr int EQUIPPED_SKILL_SLOTS = 2;
constexpr int HERB_GARDEN_PLOTS = 6;
constexpr int MAX_OPENED_CHEST_BYTES = 32;

// Mapas
constexpr int MAX_MAPS = 20;
constexpr int MAX_MAP_LAYERS = 3;
constexpr int MAX_PORTALS_PER_MAP = 16;
constexpr int MAX_TRIGGERS_PER_MAP = 32;
constexpr int MAX_SPAWNS_PER_MAP = 32;

// Save binário
constexpr int SAVE_SLOTS = 3;
constexpr uint32_t SAVE_MAGIC = 0x53464441u;  // "ADFS" little-endian
constexpr uint32_t SAVE_VERSION = 1u;

// Camera e UI
constexpr float CAMERA_LERP_SPEED = 10.0f;
constexpr int DIALOG_BOX_HEIGHT = 56;
constexpr float DIALOG_TYPEWRITER_SPEED = 55.0f;
constexpr int MENU_TABS = 5;

// Audio
constexpr float MUSIC_VOLUME_DEFAULT = 0.7f;
constexpr float SFX_VOLUME_DEFAULT = 0.8f;

// Tile flags (bitfield)
constexpr uint8_t TILE_NONE       = 0;
constexpr uint8_t TILE_SOLID      = (1u << 0);
constexpr uint8_t TILE_WATER      = (1u << 1);
constexpr uint8_t TILE_LAVA       = (1u << 2);
constexpr uint8_t TILE_ICE        = (1u << 3);
constexpr uint8_t TILE_GRASS_TALL = (1u << 4);
constexpr uint8_t TILE_NO_WALK    = (1u << 5);

// Status flags em Entity
constexpr uint32_t STATUS_NONE        = 0;
constexpr uint32_t STATUS_IRON_STANCE = (1u << 0);
constexpr uint32_t STATUS_FROZEN      = (1u << 1);
constexpr uint32_t STATUS_ROOTED      = (1u << 2);

}  // namespace AF

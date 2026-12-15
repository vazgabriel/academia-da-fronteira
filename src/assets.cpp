#include "assets.hpp"
#include "config.hpp"

#include "raylib.h"

namespace AF::Assets {

namespace {

#ifndef AF_HEADLESS
Texture2D g_world_atlas{};
Texture2D g_chars_atlas{};
bool g_loaded = false;
#endif  // AF_HEADLESS

}  // namespace

// ============================================================================
// Coordenadas puras
// ============================================================================

bool TileUV(uint16_t tile_id, int& out_col, int& out_row) {
    if (tile_id == 0 || tile_id > 255) {
        out_col = 0;
        out_row = 0;
        return false;
    }
    int idx = static_cast<int>(tile_id) - 1;
    out_col = idx % ATLAS_WORLD_COLS;
    out_row = idx / ATLAS_WORLD_COLS;
    return out_row < ATLAS_WORLD_COLS;
}

bool CharSpriteUV(int sprite_row, FacingDir facing, int anim_frame,
                  int& out_col, int& out_row) {
    if (sprite_row < 0 || sprite_row >= ATLAS_CHARS_ROWS) {
        out_col = 0;
        out_row = 0;
        return false;
    }
    int facing_idx = static_cast<int>(facing);
    if (facing_idx < 0 || facing_idx >= 4) {
        out_col = 0;
        out_row = 0;
        return false;
    }
    if (anim_frame < 0 || anim_frame >= 4) {
        out_col = 0;
        out_row = 0;
        return false;
    }
    out_col = facing_idx * 4 + anim_frame;
    out_row = sprite_row;
    return true;
}

// ============================================================================
// Carregamento e desenho (somente com janela)
// ============================================================================

#ifndef AF_HEADLESS

bool Init() {
    g_world_atlas = LoadTexture("assets/atlas/atlas_world.png");
    g_chars_atlas = LoadTexture("assets/atlas/atlas_chars.png");

    if (g_world_atlas.id != 0) {
        SetTextureFilter(g_world_atlas, TEXTURE_FILTER_POINT);
    }
    if (g_chars_atlas.id != 0) {
        SetTextureFilter(g_chars_atlas, TEXTURE_FILTER_POINT);
    }

    g_loaded = (g_world_atlas.id != 0) && (g_chars_atlas.id != 0);
    return g_loaded;
}

void Shutdown() {
    if (g_world_atlas.id != 0) {
        UnloadTexture(g_world_atlas);
        g_world_atlas = {};
    }
    if (g_chars_atlas.id != 0) {
        UnloadTexture(g_chars_atlas);
        g_chars_atlas = {};
    }
    g_loaded = false;
}

bool IsLoaded() {
    return g_loaded;
}

void DrawTile(uint16_t tile_id, float x, float y, Color tint) {
    if (tile_id == 0 || !g_loaded) {
        return;
    }

    int col = 0;
    int row = 0;
    if (!TileUV(tile_id, col, row)) {
        return;
    }

    Rectangle src = {
        static_cast<float>(col * ATLAS_WORLD_TILE_W),
        static_cast<float>(row * ATLAS_WORLD_TILE_H),
        static_cast<float>(ATLAS_WORLD_TILE_W),
        static_cast<float>(ATLAS_WORLD_TILE_H),
    };
    Rectangle dst = {x, y,
                     static_cast<float>(ATLAS_WORLD_TILE_W),
                     static_cast<float>(ATLAS_WORLD_TILE_H)};

    DrawTexturePro(g_world_atlas, src, dst, Vector2{0.0f, 0.0f}, 0.0f, tint);
}

void DrawCharSprite(int sprite_row, FacingDir facing, int anim_frame,
                    float x, float y, Color tint) {
    if (!g_loaded) {
        return;
    }

    int col = 0;
    int row = 0;
    if (!CharSpriteUV(sprite_row, facing, anim_frame, col, row)) {
        return;
    }

    Rectangle src = {
        static_cast<float>(col * ATLAS_CHARS_CELL_W),
        static_cast<float>(row * ATLAS_CHARS_CELL_H),
        static_cast<float>(ATLAS_CHARS_CELL_W),
        static_cast<float>(ATLAS_CHARS_CELL_H),
    };
    // Ancora nos pes: x centralizado, y na base do sprite
    Rectangle dst = {x - static_cast<float>(ATLAS_CHARS_CELL_W) * 0.5f,
                     y - static_cast<float>(ATLAS_CHARS_CELL_H),
                     static_cast<float>(ATLAS_CHARS_CELL_W),
                     static_cast<float>(ATLAS_CHARS_CELL_H)};

    DrawTexturePro(g_chars_atlas, src, dst, Vector2{0.0f, 0.0f}, 0.0f, tint);
}

#endif  // AF_HEADLESS

}  // namespace AF::Assets

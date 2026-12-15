#pragma once

#include "types.hpp"

namespace AF::Assets {

// ============================================================================
// Coordenadas puras dos atlases (testaveis headless, sem raylib)
// ============================================================================

// Grade do atlas de mundo (256x256, tiles 16x16, 16 colunas)
constexpr int ATLAS_WORLD_TILE_W = 16;
constexpr int ATLAS_WORLD_TILE_H = 16;
constexpr int ATLAS_WORLD_COLS = 16;

// Grade do atlas de personagens (256x624, celulas 16x24, 16 colunas, 26 linhas)
constexpr int ATLAS_CHARS_COLS = 16;
constexpr int ATLAS_CHARS_ROWS = 26;
constexpr int ATLAS_CHARS_CELL_W = 16;
constexpr int ATLAS_CHARS_CELL_H = 24;

// Converte tile_id em coluna/linha no atlas_world.
// Tile 0 = vazio (nao desenhar). Retorna false se invalido.
bool TileUV(uint16_t tile_id, int& out_col, int& out_row);

// Converte (sprite_row, facing, anim_frame) em coluna/linha no atlas_chars.
// sprite_row = linha do personagem (0..ATLAS_CHARS_ROWS-1)
// facing = direcao (Down=0, Up=1, Left=2, Right=3)
// anim_frame = 0..3
// Retorna false se estiver fora dos limites.
bool CharSpriteUV(int sprite_row, FacingDir facing, int anim_frame,
                  int& out_col, int& out_row);

// ============================================================================
// Carregamento e desenho (apenas sem AF_HEADLESS)
// ============================================================================

#ifndef AF_HEADLESS

bool Init();
void Shutdown();

bool IsLoaded();

// Desenha um tile do atlas_world na posicao (x, y) do mundo.
// Tile 0 = nada desenhado.
void DrawTile(uint16_t tile_id, float x, float y,
              Color tint = Color{255, 255, 255, 255});

// Desenha um sprite de personagem do atlas_chars ancorado nos pés:
//   x = centro horizontal, y = base (chao) do personagem.
void DrawCharSprite(int sprite_row, FacingDir facing, int anim_frame,
                    float x, float y,
                    Color tint = Color{255, 255, 255, 255});

#endif  // AF_HEADLESS

}  // namespace AF::Assets

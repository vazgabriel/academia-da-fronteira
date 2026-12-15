#pragma once

#include "types.hpp"

namespace AF::MapSys {

void Init();
void Shutdown();

const Map* GetByID(int map_id);
const Map* GetCurrent();
bool SetCurrent(int map_id);

bool CheckCollision(Rectangle rect);
bool IsSolid(int tile_x, int tile_y);
uint8_t GetTileFlags(int tile_x, int tile_y);
uint16_t GetTileAt(MapLayer layer, int tile_x, int tile_y);

Vector2 WorldToTile(Vector2 world);
Vector2 TileToWorld(Vector2 tile);

bool CheckPortals(Rectangle hitbox, int& out_target_map, Vector2& out_target_pos);
bool CheckTriggers(Rectangle hitbox, int& out_trigger_id);

// Define o retangulo visivel da camera para culling de tiles (chamado antes de DrawLayer)
void SetCameraRect(float x, float y, float w, float h);
Rectangle GetCameraRect();

void DrawLayer(MapLayer layer);
void DebugDrawOverlay();

}  // namespace AF::MapSys

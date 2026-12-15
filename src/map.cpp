#include "map.hpp"
#include "vec2.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

namespace AF::MapSys {

namespace {

std::vector<Map> g_maps;
const Map* g_current_map = nullptr;

void SetTile(Map& m, MapLayer layer, int x, int y, uint16_t tile_id) {
    if (x < 0 || x >= m.width || y < 0 || y >= m.height) return;
    size_t layer_offset = static_cast<size_t>(static_cast<int>(layer) * m.width * m.height);
    m.tiles[layer_offset + static_cast<size_t>(y * m.width + x)] = tile_id;
}

void SetColl(Map& m, int x, int y, uint8_t flags) {
    if (x < 0 || x >= m.width || y < 0 || y >= m.height) return;
    m.collision[static_cast<size_t>(y * m.width + x)] = flags;
}

Map BuildTestOakhaven() {
    Map m;
    m.id = 0;
    m.width = 30;
    m.height = 24;
    m.tile_size = TILE_SIZE;
    m.name = "Guarnicao de Oakhaven (Teste)";
    m.music = MusicID::Oakhaven;
    m.tiles.assign(static_cast<size_t>(MAX_MAP_LAYERS * m.width * m.height), 0);
    m.collision.assign(static_cast<size_t>(m.width * m.height), TILE_NONE);

    // Chao de grama + estrada central de terra
    for (int y = 0; y < m.height; ++y) {
        for (int x = 0; x < m.width; ++x) {
            SetTile(m, MapLayer::Ground, x, y, 1);
            if (x >= 13 && x <= 16) {
                SetTile(m, MapLayer::Ground, x, y, 2);
            }
        }
    }

    // Bordas solidas (muros/agua), deixando passagem no Portao Norte
    for (int x = 0; x < m.width; ++x) {
        if (x < 13 || x > 16) {
            SetTile(m, MapLayer::Objects, x, 0, 4);
            SetColl(m, x, 0, TILE_SOLID);
        }
        SetTile(m, MapLayer::Objects, x, m.height - 1, 4);
        SetColl(m, x, m.height - 1, TILE_SOLID);
    }
    for (int y = 0; y < m.height; ++y) {
        SetTile(m, MapLayer::Objects, 0, y, 4);
        SetColl(m, 0, y, TILE_SOLID);
        SetTile(m, MapLayer::Objects, m.width - 1, y, 4);
        SetColl(m, m.width - 1, y, TILE_SOLID);
    }

    // Arvores com tronco em Objects e copa em Overhead (para testar ordenacao de camadas!)
    const int trees[][2] = {{4, 5}, {8, 5}, {21, 5}, {25, 5}, {6, 16}, {23, 16}};
    for (const auto& t : trees) {
        SetTile(m, MapLayer::Objects, t[0], t[1], 5);
        SetColl(m, t[0], t[1], TILE_SOLID);
        SetTile(m, MapLayer::Overhead, t[0], t[1] - 1, 8);
    }

    // Portal norte -> Trilha do Musgo (mapa 1)
    m.portals.push_back(Portal{
        Rectangle{13.0f * TILE_SIZE, 0.0f, 4.0f * TILE_SIZE, 1.0f * TILE_SIZE},
        1,
        Vector2{15.0f * TILE_SIZE, 20.0f * TILE_SIZE}
    });

    // Trigger no patio
    m.triggers.push_back(MapTrigger{
        Rectangle{14.0f * TILE_SIZE, 10.0f * TILE_SIZE, 2.0f * TILE_SIZE, 2.0f * TILE_SIZE},
        100
    });

    // Spawns: Vane + 2 moradores + 1 bau de teste
    m.spawns.push_back(MapSpawn{{15.0f * TILE_SIZE, 9.0f * TILE_SIZE}, EntityType::NPC, 0, 100});
    m.spawns.push_back(MapSpawn{{9.0f * TILE_SIZE, 12.0f * TILE_SIZE}, EntityType::NPC, 3, 101});
    m.spawns.push_back(MapSpawn{{20.0f * TILE_SIZE, 12.0f * TILE_SIZE}, EntityType::NPC, 2, 102});
    m.spawns.push_back(MapSpawn{{11.0f * TILE_SIZE, 15.0f * TILE_SIZE}, EntityType::Chest, 0, 0});
    return m;
}

Map BuildTestForest() {
    Map m;
    m.id = 1;
    m.width = 30;
    m.height = 24;
    m.tile_size = TILE_SIZE;
    m.name = "Trilha do Musgo (Teste)";
    m.music = MusicID::Forest;
    m.tiles.assign(static_cast<size_t>(MAX_MAP_LAYERS * m.width * m.height), 0);
    m.collision.assign(static_cast<size_t>(m.width * m.height), TILE_NONE);

    for (int y = 0; y < m.height; ++y) {
        for (int x = 0; x < m.width; ++x) {
            SetTile(m, MapLayer::Ground, x, y, 1);
            if (x >= 13 && x <= 16 && y >= 10) {
                SetTile(m, MapLayer::Ground, x, y, 2);
            }
        }
    }

    for (int x = 0; x < m.width; ++x) {
        SetTile(m, MapLayer::Objects, x, 0, 5);
        SetColl(m, x, 0, TILE_SOLID);
        if (x < 13 || x > 16) {
            SetTile(m, MapLayer::Objects, x, m.height - 1, 5);
            SetColl(m, x, m.height - 1, TILE_SOLID);
        }
    }
    for (int y = 0; y < m.height; ++y) {
        SetTile(m, MapLayer::Objects, 0, y, 5);
        SetColl(m, 0, y, TILE_SOLID);
        SetTile(m, MapLayer::Objects, m.width - 1, y, 5);
        SetColl(m, m.width - 1, y, TILE_SOLID);
    }

    // Portal sul -> volta para Oakhaven (mapa 0)
    m.portals.push_back(Portal{
        Rectangle{13.0f * TILE_SIZE, 23.0f * TILE_SIZE, 4.0f * TILE_SIZE, 1.0f * TILE_SIZE},
        0,
        Vector2{15.0f * TILE_SIZE, 3.0f * TILE_SIZE}
    });

    // Inimigos de teste: 2 Slimes + 1 Lobo
    m.spawns.push_back(MapSpawn{{10.0f * TILE_SIZE, 10.0f * TILE_SIZE}, EntityType::Enemy, static_cast<int>(EnemyType::Slime), 0});
    m.spawns.push_back(MapSpawn{{20.0f * TILE_SIZE, 10.0f * TILE_SIZE}, EntityType::Enemy, static_cast<int>(EnemyType::Slime), 0});
    m.spawns.push_back(MapSpawn{{15.0f * TILE_SIZE, 6.0f * TILE_SIZE},  EntityType::Enemy, static_cast<int>(EnemyType::Wolf), 0});
    return m;
}

#ifndef AF_HEADLESS
Color GetPlaceholderTileColor(uint16_t tile_id) {
    switch (tile_id) {
        case 1: return Color{46, 125, 50, 255};    // Grama
        case 2: return Color{141, 110, 82, 255};   // Terra
        case 3: return Color{33, 120, 200, 255};   // Agua
        case 4: return Color{96, 102, 112, 255};   // Parede
        case 5: return Color{27, 79, 36, 255};     // Tronco/Arvore
        case 6: return Color{216, 72, 124, 255};   // Flor
        case 7: return Color{121, 76, 40, 255};    // Cerca
        case 8: return Color{22, 96, 38, 220};     // Copa overhead
        default: return MAGENTA;
    }
}
#endif

}  // namespace

void Init() {
    g_maps.clear();
    g_maps.reserve(4);
    g_maps.push_back(BuildTestOakhaven());
    g_maps.push_back(BuildTestForest());
    g_current_map = &g_maps[0];
}

void Shutdown() {
    g_current_map = nullptr;
    g_maps.clear();
}

const Map* GetByID(int map_id) {
    if (map_id < 0 || map_id >= static_cast<int>(g_maps.size())) return nullptr;
    return &g_maps[static_cast<size_t>(map_id)];
}

const Map* GetCurrent() {
    return g_current_map;
}

bool SetCurrent(int map_id) {
    const Map* m = GetByID(map_id);
    if (!m) return false;
    g_current_map = m;
    return true;
}

bool CheckCollision(Rectangle rect) {
    if (!g_current_map) return false;
    const Map& m = *g_current_map;

    int start_x = static_cast<int>(std::floor(rect.x / m.tile_size));
    int end_x = static_cast<int>(std::floor((rect.x + rect.width - 0.01f) / m.tile_size));
    int start_y = static_cast<int>(std::floor(rect.y / m.tile_size));
    int end_y = static_cast<int>(std::floor((rect.y + rect.height - 0.01f) / m.tile_size));

    for (int y = start_y; y <= end_y; ++y) {
        for (int x = start_x; x <= end_x; ++x) {
            if (IsSolid(x, y)) return true;
        }
    }
    return false;
}

bool IsSolid(int tile_x, int tile_y) {
    if (!g_current_map) return true;
    const Map& m = *g_current_map;
    if (tile_x < 0 || tile_x >= m.width || tile_y < 0 || tile_y >= m.height) return true;
    return (m.collision[static_cast<size_t>(tile_y * m.width + tile_x)] & TILE_SOLID) != 0;
}

uint8_t GetTileFlags(int tile_x, int tile_y) {
    if (!g_current_map) return TILE_SOLID;
    const Map& m = *g_current_map;
    if (tile_x < 0 || tile_x >= m.width || tile_y < 0 || tile_y >= m.height) return TILE_SOLID;
    return m.collision[static_cast<size_t>(tile_y * m.width + tile_x)];
}

uint16_t GetTileAt(MapLayer layer, int tile_x, int tile_y) {
    if (!g_current_map) return 0;
    const Map& m = *g_current_map;
    int li = static_cast<int>(layer);
    if (li < 0 || li >= MAX_MAP_LAYERS) return 0;
    if (tile_x < 0 || tile_x >= m.width || tile_y < 0 || tile_y >= m.height) return 0;
    size_t idx = static_cast<size_t>(li * m.width * m.height + tile_y * m.width + tile_x);
    return m.tiles[idx];
}

Vector2 WorldToTile(Vector2 world) {
    int ts = g_current_map ? g_current_map->tile_size : TILE_SIZE;
    return {std::floor(world.x / ts), std::floor(world.y / ts)};
}

Vector2 TileToWorld(Vector2 tile) {
    int ts = g_current_map ? g_current_map->tile_size : TILE_SIZE;
    return {tile.x * ts, tile.y * ts};
}

bool CheckPortals(Rectangle hitbox, int& out_target_map, Vector2& out_target_pos) {
    if (!g_current_map) return false;
    for (const Portal& p : g_current_map->portals) {
        if (RectOverlaps(hitbox, p.bounds)) {
            out_target_map = p.target_map_id;
            out_target_pos = p.target_pos;
            return true;
        }
    }
    return false;
}

bool CheckTriggers(Rectangle hitbox, int& out_trigger_id) {
    if (!g_current_map) return false;
    for (const MapTrigger& t : g_current_map->triggers) {
        if (RectOverlaps(hitbox, t.bounds)) {
            out_trigger_id = t.trigger_id;
            return true;
        }
    }
    return false;
}

void DrawLayer(MapLayer layer) {
#ifdef AF_HEADLESS
    (void)layer;
#else
    if (!g_current_map) return;
    const Map& m = *g_current_map;
    int ts = m.tile_size;
    size_t base = static_cast<size_t>(static_cast<int>(layer) * m.width * m.height);

    for (int y = 0; y < m.height; ++y) {
        for (int x = 0; x < m.width; ++x) {
            uint16_t tid = m.tiles[base + static_cast<size_t>(y * m.width + x)];
            if (tid == 0) continue;
            DrawRectangle(x * ts, y * ts, ts, ts, GetPlaceholderTileColor(tid));
        }
    }
#endif
}

void DebugDrawOverlay() {
#ifndef AF_HEADLESS
    if (!g_current_map) return;
    const Map& m = *g_current_map;
    int ts = m.tile_size;
    for (int y = 0; y < m.height; ++y) {
        for (int x = 0; x < m.width; ++x) {
            uint8_t flags = m.collision[static_cast<size_t>(y * m.width + x)];
            if (flags & TILE_SOLID) {
                DrawRectangleLines(x * ts, y * ts, ts, ts, Color{255, 60, 60, 140});
            }
        }
    }
    for (const Portal& p : m.portals) {
        DrawRectangleLinesEx(p.bounds, 1.0f, GREEN);
    }
    for (const MapTrigger& t : m.triggers) {
        DrawRectangleLinesEx(t.bounds, 1.0f, YELLOW);
    }
#endif
}

}  // namespace AF::MapSys

#include "map.hpp"
#include "vec2.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

#ifndef AF_HEADLESS
#include "assets.hpp"
#endif

namespace AF::MapSys {

namespace {

std::vector<Map> g_maps;
const Map* g_current_map = nullptr;
Rectangle g_camera_rect = {0.0f, 0.0f, static_cast<float>(GAME_WIDTH), static_cast<float>(GAME_HEIGHT)};

constexpr uint32_t AFMAP_MAGIC = 0x504D4641u;  // "AFMP" little-endian
constexpr uint16_t AFMAP_VERSION = 1;

bool ReadU32(FILE* f, uint32_t& out) {
    return std::fread(&out, sizeof(uint32_t), 1, f) == 1;
}

bool ReadU16(FILE* f, uint16_t& out) {
    return std::fread(&out, sizeof(uint16_t), 1, f) == 1;
}

bool ReadU8(FILE* f, uint8_t& out) {
    return std::fread(&out, sizeof(uint8_t), 1, f) == 1;
}

bool LoadMapFromFile(const char* path, Map& out) {
    FILE* f = std::fopen(path, "rb");
    if (!f) {
        std::fprintf(stderr, "MapSys: nao foi possivel abrir %s\n", path);
        return false;
    }

    uint32_t magic = 0;
    uint16_t version = 0;
    uint16_t map_id = 0;
    uint16_t width = 0;
    uint16_t height = 0;
    uint8_t music_id = 0;
    uint8_t portal_count = 0;
    uint8_t trigger_count = 0;
    uint8_t spawn_count = 0;
    char name[33] = {0};

    if (!ReadU32(f, magic)) { std::fclose(f); return false; }
    if (magic != AFMAP_MAGIC) { std::fclose(f); return false; }
    if (!ReadU16(f, version)) { std::fclose(f); return false; }
    if (version != AFMAP_VERSION) { std::fclose(f); return false; }
    if (!ReadU16(f, map_id)) { std::fclose(f); return false; }
    if (!ReadU16(f, width)) { std::fclose(f); return false; }
    if (!ReadU16(f, height)) { std::fclose(f); return false; }
    if (!ReadU8(f, music_id)) { std::fclose(f); return false; }
    if (!ReadU8(f, portal_count)) { std::fclose(f); return false; }
    if (!ReadU8(f, trigger_count)) { std::fclose(f); return false; }
    if (!ReadU8(f, spawn_count)) { std::fclose(f); return false; }
    if (std::fread(name, 1, 32, f) != 32) { std::fclose(f); return false; }
    name[32] = '\0';

    out.id = static_cast<int>(map_id);
    out.width = static_cast<int>(width);
    out.height = static_cast<int>(height);

    // Validacao de cabecalho
    if (width == 0 || height == 0) {
        std::fclose(f);
        return false;
    }
    if (portal_count > MAX_PORTALS_PER_MAP || trigger_count > MAX_TRIGGERS_PER_MAP ||
        spawn_count > MAX_SPAWNS_PER_MAP) {
        std::fclose(f);
        return false;
    }

    out.tile_size = TILE_SIZE;
    out.name = name;
    out.music = static_cast<MusicID>(music_id);

    size_t tile_count = static_cast<size_t>(width) * static_cast<size_t>(height);
    size_t tiles_total = static_cast<size_t>(MAX_MAP_LAYERS) * tile_count;

    out.tiles.assign(tiles_total, 0);
    out.collision.assign(tile_count, TILE_NONE);

    // Tiles: 3 camadas de uint16_t
    for (size_t i = 0; i < tiles_total; ++i) {
        uint16_t t = 0;
        if (std::fread(&t, sizeof(uint16_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        out.tiles[i] = t;
    }

    // Collision: uint8_t por tile
    for (size_t i = 0; i < tile_count; ++i) {
        uint8_t c = 0;
        if (std::fread(&c, sizeof(uint8_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        out.collision[i] = c;
    }

    // Portais
    for (uint8_t i = 0; i < portal_count; ++i) {
        Portal p{};
        if (std::fread(&p.bounds, sizeof(Rectangle), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        int32_t tm = 0;
        if (std::fread(&tm, sizeof(int32_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        p.target_map_id = tm;
        float tx = 0.0f, ty = 0.0f;
        if (std::fread(&tx, sizeof(float), 1, f) != 1 || std::fread(&ty, sizeof(float), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        p.target_pos = {tx, ty};
        int32_t rf = 0;
        if (std::fread(&rf, sizeof(int32_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        (void)rf;  // req_flag reservado para futuro
        out.portals.push_back(p);
    }

    // Triggers
    for (uint8_t i = 0; i < trigger_count; ++i) {
        MapTrigger t{};
        if (std::fread(&t.bounds, sizeof(Rectangle), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        int32_t tid = 0;
        if (std::fread(&tid, sizeof(int32_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        t.trigger_id = tid;
        int32_t ttype = 0, tparam = 0;
        if (std::fread(&ttype, sizeof(int32_t), 1, f) != 1 ||
            std::fread(&tparam, sizeof(int32_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        (void)ttype;
        (void)tparam;
        out.triggers.push_back(t);
    }

    // Spawns
    for (uint8_t i = 0; i < spawn_count; ++i) {
        MapSpawn s{};
        float x = 0.0f, y = 0.0f;
        if (std::fread(&x, sizeof(float), 1, f) != 1 || std::fread(&y, sizeof(float), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        s.pos = {x, y};
        int32_t et = 0, st = 0, did = 0;
        if (std::fread(&et, sizeof(int32_t), 1, f) != 1 ||
            std::fread(&st, sizeof(int32_t), 1, f) != 1 ||
            std::fread(&did, sizeof(int32_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        // min_chapter, max_chapter, flag_id nao estao no struct MapSpawn (apenas para uso do build_maps)
        // Ignoramos os 3 int32_t restantes do spawn no binario
        int32_t min_ch = 0, max_ch = 0, flag = 0;
        if (std::fread(&min_ch, sizeof(int32_t), 1, f) != 1 ||
            std::fread(&max_ch, sizeof(int32_t), 1, f) != 1 ||
            std::fread(&flag, sizeof(int32_t), 1, f) != 1) {
            std::fclose(f);
            return false;
        }
        (void)min_ch;
        (void)max_ch;
        (void)flag;
        if (std::ferror(f)) {
            std::fclose(f);
            return false;
        }

        s.type = static_cast<EntityType>(et);
        s.subtype_id = st;
        s.dialogue_id = did;
        out.spawns.push_back(s);
    }

    std::fclose(f);
    return true;
}

}  // namespace

void Init() {
    g_maps.clear();
    g_maps.reserve(MAX_MAPS);

    namespace fs = std::filesystem;
    std::string assets_dir = "assets/maps";
    if (!fs::exists(assets_dir)) {
        std::fprintf(stderr, "MapSys: diretorio %s nao encontrado, nenhum mapa carregado.\n", assets_dir.c_str());
        return;
    }

    // Carregar mapas em ordem de map_id (map_00.afmap, map_01.afmap, ...)
    for (int mid = 0; mid < MAX_MAPS; ++mid) {
        char path[256];
        std::snprintf(path, sizeof(path), "%s/map_%02d.afmap", assets_dir.c_str(), mid);
        if (!fs::exists(path)) continue;

        Map m{};
        if (LoadMapFromFile(path, m)) {
            g_maps.push_back(std::move(m));
        }
    }

    if (!g_maps.empty()) {
        g_current_map = &g_maps[0];
    }
}

void Shutdown() {
    g_current_map = nullptr;
    g_maps.clear();
    g_camera_rect = {0.0f, 0.0f, static_cast<float>(GAME_WIDTH), static_cast<float>(GAME_HEIGHT)};
}

void SetCameraRect(float x, float y, float w, float h) {
    g_camera_rect = {x, y, w, h};
}

Rectangle GetCameraRect() {
    return g_camera_rect;
}

const Map* GetByID(int map_id) {
    for (const Map& m : g_maps) {
        if (m.id == map_id) return &m;
    }
    return nullptr;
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

    // Culling: calcular range de tiles visiveis pelo retangulo da camera
    int start_x = static_cast<int>(std::floor(g_camera_rect.x / ts));
    int end_x = static_cast<int>(std::floor((g_camera_rect.x + g_camera_rect.width) / ts));
    int start_y = static_cast<int>(std::floor(g_camera_rect.y / ts));
    int end_y = static_cast<int>(std::floor((g_camera_rect.y + g_camera_rect.height) / ts));

    // Clamp aos limites do mapa
    if (start_x < 0) start_x = 0;
    if (start_y < 0) start_y = 0;
    if (end_x >= m.width) end_x = m.width - 1;
    if (end_y >= m.height) end_y = m.height - 1;

    for (int y = start_y; y <= end_y; ++y) {
        for (int x = start_x; x <= end_x; ++x) {
            uint16_t tid = m.tiles[base + static_cast<size_t>(y * m.width + x)];
            if (tid == 0) continue;
            Assets::DrawTile(tid, static_cast<float>(x * ts), static_cast<float>(y * ts));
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

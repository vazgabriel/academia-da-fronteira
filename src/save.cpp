#include "save.hpp"
#include "data_tables.hpp"
#include "game.hpp"

#include <array>
#include <cstdio>
#include <cstring>

namespace AF::Save {

namespace {

std::array<uint32_t, 256> BuildCRCTable() {
    std::array<uint32_t, 256> table{};
    for (uint32_t i = 0; i < 256u; ++i) {
        uint32_t c = i;
        for (int j = 0; j < 8; ++j) {
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
        table[i] = c;
    }
    return table;
}

const std::array<uint32_t, 256> kCrcTable = BuildCRCTable();

bool ValidateSave(const SaveData& data) {
    if (data.magic != SAVE_MAGIC) return false;
    if (data.version != SAVE_VERSION) return false;
    if (data.checksum != CalculateCRC32(data)) return false;
    if (data.current_chapter > 5) return false;
    if (data.player_class >= static_cast<uint8_t>(PlayerClass::Count)) return false;
    if (data.player_level < 1 || data.player_level > MAX_LEVEL) return false;
    if (data.current_map_id >= MAX_MAPS) return false;
    return true;
}

}  // namespace

uint32_t CalculateCRC32(const SaveData& data) {
    const auto* bytes = reinterpret_cast<const uint8_t*>(&data);
    constexpr size_t kPayloadSize = offsetof(SaveData, checksum);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < kPayloadSize; ++i) {
        crc = kCrcTable[(crc ^ bytes[i]) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

void Pack(const SimState& sim, SaveData& out_data) {
    std::memset(&out_data, 0, sizeof(SaveData));
    out_data.magic = SAVE_MAGIC;
    out_data.version = SAVE_VERSION;
    out_data.current_chapter = static_cast<uint8_t>(sim.current_chapter);
    out_data.player_class = static_cast<uint8_t>(sim.player_class);
    out_data.player_level = static_cast<uint8_t>(sim.player_level);
    out_data.player_xp = sim.player_xp;
    out_data.xp_to_next_level = sim.xp_to_next_level;
    out_data.gold = sim.gold;
    out_data.current_map_id = static_cast<uint16_t>(sim.current_map_id);
    out_data.equipped_weapon = static_cast<uint16_t>(sim.equipped_weapon);
    out_data.equipped_armor = static_cast<uint16_t>(sim.equipped_armor);
    out_data.equipped_accessory = static_cast<uint16_t>(sim.equipped_accessory);

    const Entity* player = Game::GetPlayer(sim);
    if (player) {
        out_data.player_facing = static_cast<uint8_t>(player->facing);
        out_data.player_hp = player->hp;
        out_data.player_mp = player->mp;
        out_data.player_x = player->pos.x;
        out_data.player_y = player->pos.y;
    }

    for (int i = 0; i < EQUIPPED_SKILL_SLOTS; ++i) {
        out_data.equipped_skills[i] = static_cast<int8_t>(sim.equipped_skills[static_cast<size_t>(i)]);
    }
    std::memcpy(out_data.inventory, sim.inventory.data(), sizeof(out_data.inventory));
    std::memcpy(out_data.story_flags, sim.story_flags.data(), sizeof(out_data.story_flags));
    std::memcpy(out_data.npc_affinity, sim.npc_affinity.data(), sizeof(out_data.npc_affinity));
    std::memcpy(out_data.opened_chests, sim.opened_chests.data(), sizeof(out_data.opened_chests));
    std::memcpy(out_data.herb_stage, sim.herb_stage.data(), sizeof(out_data.herb_stage));
    std::memcpy(out_data.herb_type, sim.herb_type.data(), sizeof(out_data.herb_type));
    out_data.playtime_seconds = sim.playtime_seconds;
    out_data.checksum = CalculateCRC32(out_data);
}

bool Unpack(const SaveData& data, SimState& sim) {
    if (!ValidateSave(data)) return false;

    Game::NewGame(sim);
    sim.current_chapter = data.current_chapter;
    sim.player_class = static_cast<PlayerClass>(data.player_class);
    sim.player_level = data.player_level;
    sim.player_xp = data.player_xp;
    sim.xp_to_next_level = (data.xp_to_next_level > 0) ? data.xp_to_next_level : BASE_XP_TO_LEVEL;
    sim.gold = data.gold;
    sim.equipped_weapon = static_cast<ItemID>(data.equipped_weapon);
    sim.equipped_armor = static_cast<ItemID>(data.equipped_armor);
    sim.equipped_accessory = static_cast<ItemID>(data.equipped_accessory);

    for (int i = 0; i < EQUIPPED_SKILL_SLOTS; ++i) {
        sim.equipped_skills[static_cast<size_t>(i)] = data.equipped_skills[i];
    }
    std::memcpy(sim.inventory.data(), data.inventory, sizeof(data.inventory));
    std::memcpy(sim.story_flags.data(), data.story_flags, sizeof(data.story_flags));
    std::memcpy(sim.npc_affinity.data(), data.npc_affinity, sizeof(data.npc_affinity));
    std::memcpy(sim.opened_chests.data(), data.opened_chests, sizeof(data.opened_chests));
    std::memcpy(sim.herb_stage.data(), data.herb_stage, sizeof(data.herb_stage));
    std::memcpy(sim.herb_type.data(), data.herb_type, sizeof(data.herb_type));
    sim.playtime_seconds = data.playtime_seconds;

    Game::SyncClassSkills(sim);
    Game::LoadMap(sim, data.current_map_id, Vector2{data.player_x, data.player_y});

    Entity* player = Game::GetPlayer(sim);
    if (player) {
        player->facing = static_cast<FacingDir>(data.player_facing);
        player->hp = (data.player_hp > 0 && data.player_hp <= player->max_hp) ? data.player_hp : player->max_hp;
        player->mp = (data.player_mp >= 0 && data.player_mp <= player->max_mp) ? data.player_mp : player->max_mp;
    }
    sim.state = GameStateType::Playing;
    return true;
}

std::string GetSlotFilename(int slot, const std::string& dir) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "/save_%d.dat", slot);
    return dir + buf;
}

bool WriteSlot(const SimState& sim, int slot, const std::string& dir) {
    if (slot < 0 || slot >= SAVE_SLOTS) return false;
    SaveData data{};
    Pack(sim, data);

    std::string final_path = GetSlotFilename(slot, dir);
    std::string tmp_path = final_path + ".tmp";

    FILE* f = std::fopen(tmp_path.c_str(), "wb");
    if (!f) return false;
    size_t written = std::fwrite(&data, sizeof(SaveData), 1, f);
    int close_res = std::fclose(f);
    if (written != 1 || close_res != 0) {
        std::remove(tmp_path.c_str());
        return false;
    }
    if (std::rename(tmp_path.c_str(), final_path.c_str()) != 0) {
        std::remove(tmp_path.c_str());
        return false;
    }
    return true;
}

bool ReadSlot(SimState& sim, int slot, const std::string& dir) {
    if (slot < 0 || slot >= SAVE_SLOTS) return false;
    std::string path = GetSlotFilename(slot, dir);
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;

    SaveData data{};
    size_t read = std::fread(&data, sizeof(SaveData), 1, f);
    std::fclose(f);
    if (read != 1) return false;
    return Unpack(data, sim);
}

bool DeleteSlot(int slot, const std::string& dir) {
    if (slot < 0 || slot >= SAVE_SLOTS) return false;
    return std::remove(GetSlotFilename(slot, dir).c_str()) == 0;
}

SaveSlotInfo GetSlotInfo(int slot, const std::string& dir) {
    SaveSlotInfo info{};
    if (slot < 0 || slot >= SAVE_SLOTS) return info;
    FILE* f = std::fopen(GetSlotFilename(slot, dir).c_str(), "rb");
    if (!f) return info;

    info.exists = true;
    SaveData data{};
    size_t read = std::fread(&data, sizeof(SaveData), 1, f);
    std::fclose(f);

    if (read == 1 && ValidateSave(data)) {
        info.valid = true;
        info.chapter = data.current_chapter;
        info.level = data.player_level;
        info.player_class = static_cast<PlayerClass>(data.player_class);
        info.playtime_seconds = data.playtime_seconds;
    }
    return info;
}

}  // namespace AF::Save

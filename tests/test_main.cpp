#include "assets.hpp"
#include "audio.hpp"
#include "combat.hpp"
#include "config.hpp"
#include "data_tables.hpp"
#include "entity.hpp"
#include "game.hpp"
#include "map.hpp"
#include "particle.hpp"
#include "save.hpp"
#include "types.hpp"
#include "ui.hpp"
#include "utils.hpp"
#include "vec2.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace AF;

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        return 1; \
    } \
} while (0)

namespace {

int TestUtils() {
    ASSERT_TRUE(Utils::FormatNumber(0) == "0");
    ASSERT_TRUE(Utils::FormatNumber(999) == "999");
    ASSERT_TRUE(Utils::FormatNumber(1000) == "1.000");
    ASSERT_TRUE(Utils::FormatNumber(1234567) == "1.234.567");
    ASSERT_TRUE(Utils::FormatNumber(-5000) == "-5.000");

    ASSERT_TRUE(Utils::FormatTime(65.0f) == "1:05");
    ASSERT_TRUE(Utils::FormatTime(3661.0f) == "1:01:01");

    Color c = Utils::ColorLerp(Color{0, 0, 0, 255}, Color{100, 200, 50, 255}, 0.5f);
    ASSERT_TRUE(c.r == 50 && c.g == 100 && c.b == 25);
    return 0;
}

int TestAssetsUV() {
    // TileUV: tile 0 = vazio (invalido)
    int col = -1, row = -1;
    ASSERT_TRUE(!Assets::TileUV(0, col, row));
    ASSERT_TRUE(col == 0 && row == 0);

    // TileUV: tile 1 = col 0, row 0
    ASSERT_TRUE(Assets::TileUV(1, col, row));
    ASSERT_TRUE(col == 0 && row == 0);

    // TileUV: tile 2 = col 1, row 0
    ASSERT_TRUE(Assets::TileUV(2, col, row));
    ASSERT_TRUE(col == 1 && row == 0);

    // TileUV: tile 17 = col 0, row 1 (16 tiles por linha)
    ASSERT_TRUE(Assets::TileUV(17, col, row));
    ASSERT_TRUE(col == 0 && row == 1);

    // TileUV: tile 256 = fora do range
    ASSERT_TRUE(!Assets::TileUV(256, col, row));

    // CharSpriteUV: linha 0 (Aprendiz), Down, frame 0 = col 0, row 0
    ASSERT_TRUE(Assets::CharSpriteUV(0, FacingDir::Down, 0, col, row));
    ASSERT_TRUE(col == 0 && row == 0);

    // CharSpriteUV: linha 0, Down, frame 3 = col 3, row 0
    ASSERT_TRUE(Assets::CharSpriteUV(0, FacingDir::Down, 3, col, row));
    ASSERT_TRUE(col == 3 && row == 0);

    // CharSpriteUV: linha 0, Up, frame 0 = col 4, row 0
    ASSERT_TRUE(Assets::CharSpriteUV(0, FacingDir::Up, 0, col, row));
    ASSERT_TRUE(col == 4 && row == 0);

    // CharSpriteUV: linha 0, Right, frame 3 = col 15, row 0
    ASSERT_TRUE(Assets::CharSpriteUV(0, FacingDir::Right, 3, col, row));
    ASSERT_TRUE(col == 15 && row == 0);

    // CharSpriteUV: linha 4 (Vane), Down, frame 0 = col 0, row 4
    ASSERT_TRUE(Assets::CharSpriteUV(4, FacingDir::Down, 0, col, row));
    ASSERT_TRUE(col == 0 && row == 4);

    // CharSpriteUV: linha 18 (Slime), Down, frame 0 = col 0, row 18
    ASSERT_TRUE(Assets::CharSpriteUV(18, FacingDir::Down, 0, col, row));
    ASSERT_TRUE(col == 0 && row == 18);

    // CharSpriteUV: linha 25 (Nucleo Prateado), Right, frame 3 = col 15, row 25
    ASSERT_TRUE(Assets::CharSpriteUV(25, FacingDir::Right, 3, col, row));
    ASSERT_TRUE(col == 15 && row == 25);

    // CharSpriteUV: linha invalida (-1 e 26)
    ASSERT_TRUE(!Assets::CharSpriteUV(-1, FacingDir::Down, 0, col, row));
    ASSERT_TRUE(!Assets::CharSpriteUV(26, FacingDir::Down, 0, col, row));

    // CharSpriteUV: facing invalido (5)
    ASSERT_TRUE(!Assets::CharSpriteUV(0, static_cast<FacingDir>(5), 0, col, row));

    // CharSpriteUV: frame invalido (4)
    ASSERT_TRUE(!Assets::CharSpriteUV(0, FacingDir::Down, 4, col, row));

    return 0;
}

int TestMapAndMovement() {
    SimState sim{};
    Game::InitSim(sim);
    Game::NewGame(sim);

    ASSERT_TRUE(MapSys::GetCurrent() != nullptr);
    ASSERT_TRUE(MapSys::GetCurrent()->id == 0);
    ASSERT_TRUE(MapSys::IsSolid(0, 0));
    ASSERT_TRUE(!MapSys::IsSolid(15, 0));  // Portao Norte aberto

    InputState in{};

    // Verificar spawns em Oakhaven (mapa 0): 3 NPCs + 1 Chest
    int npc_count = 0;
    int chest_count = 0;
    for (int i = 0; i < MAX_ENTITIES; ++i) {
        const Entity& ent = sim.entities[static_cast<size_t>(i)];
        if (!ent.active) continue;
        if (ent.type == EntityType::NPC) {
            npc_count++;
            ASSERT_TRUE(ent.pos.x > 0.0f && ent.pos.x < 30.0f * TILE_SIZE);
            ASSERT_TRUE(ent.pos.y > 0.0f && ent.pos.y < 24.0f * TILE_SIZE);
        } else if (ent.type == EntityType::Chest) {
            chest_count++;
            ASSERT_TRUE(ent.pos.x > 0.0f && ent.pos.x < 30.0f * TILE_SIZE);
            ASSERT_TRUE(ent.pos.y > 0.0f && ent.pos.y < 24.0f * TILE_SIZE);
        }
    }
    ASSERT_TRUE(npc_count == 3);
    ASSERT_TRUE(chest_count == 1);

    // Verificar que CheckTriggers detecta o trigger 100 no mapa 0
    Entity* player = Game::GetPlayer(sim);
    ASSERT_TRUE(player != nullptr);
    Rectangle trigger_test_rect{224.0f, 160.0f, 32.0f, 32.0f};  // cobre o trigger 100
    int trigger_id = -1;
    ASSERT_TRUE(MapSys::CheckTriggers(trigger_test_rect, trigger_id));
    ASSERT_TRUE(trigger_id == 100);

    // Transicao de portal para o mapa 1 (Trilha do Musgo)
    player->pos = Vector2{15.0f * TILE_SIZE, 1.2f * TILE_SIZE};
    in = InputState{};
    in.move_y = -1.0f;
    for (int i = 0; i < 30; ++i) {
        Game::Update(sim, FIXED_DT, in);
        ClearInputEdgeTriggers(in);
        if (sim.current_map_id == 1) break;
    }
    ASSERT_TRUE(sim.current_map_id == 1);
    ASSERT_TRUE(MapSys::GetCurrent()->id == 1);

    // player nao deve estar em (0,0) apos portal - deve estar no target_pos (240, 320)
    player = Game::GetPlayer(sim);
    ASSERT_TRUE(player != nullptr);
    ASSERT_TRUE(player->pos.x > 200.0f && player->pos.x < 280.0f);
    ASSERT_TRUE(player->pos.y > 280.0f && player->pos.y < 360.0f);

    // Verificar spawns em map_01: 3 inimigos
    int enemy_count = 0;
    for (int i = 0; i < MAX_ENTITIES; ++i) {
        const Entity& ent = sim.entities[static_cast<size_t>(i)];
        if (!ent.active || ent.type != EntityType::Enemy) continue;
        enemy_count++;
    }
    ASSERT_TRUE(enemy_count == 3);

    return 0;
}

int TestCombatAndRegressions() {
    Utils::SeedRNG(42u);
    SimState sim{};
    Game::InitSim(sim);
    Game::NewGame(sim);

    // Regressao 1: Troca de classe nao vaza entidades no pool
    int before_count = EntitySys::CountActive(sim);
    Game::SwitchClass(sim, PlayerClass::Swordsman);
    Game::SwitchClass(sim, PlayerClass::Archer);
    Game::SwitchClass(sim, PlayerClass::Mage);
    ASSERT_TRUE(EntitySys::CountActive(sim) == before_count);

    // Regressao 2: Regeneracao de MP com acumulador float funciona a 60 Hz
    Entity* player = Game::GetPlayer(sim);
    ASSERT_TRUE(player != nullptr);
    player->mp = 0;
    InputState idle{};
    for (int i = 0; i < 60; ++i) {  // 1 segundo -> ~2 MP
        Game::Update(sim, FIXED_DT, idle);
    }
    ASSERT_TRUE(player->mp >= 2);

    // Regressao 3: Knockback move inimigo mesmo durante Stunned e flash_timer decai
    Game::LoadMap(sim, 1, Vector2{15.0f * TILE_SIZE, 15.0f * TILE_SIZE});
    Entity* enemy = EntitySys::SpawnEnemy(sim, EnemyType::Slime, Vector2{140.0f, 140.0f});
    ASSERT_TRUE(enemy != nullptr);
    float old_x = enemy->pos.x;
    Combat::ApplyDamageToEnemy(sim, *enemy, 5, Vector2{120.0f, 0.0f});
    ASSERT_TRUE(enemy->flash_timer > 0.0f);
    // Avanca alem do hitstop e do flash
    for (int i = 0; i < 20; ++i) {
        Game::Update(sim, FIXED_DT, idle);
    }
    ASSERT_TRUE(enemy->pos.x > old_x + 2.0f);
    ASSERT_TRUE(enemy->flash_timer == 0.0f);

    // Regressao 4: Drop pula em Z sem cair para o sul e e coletado ao encostar
    player = Game::GetPlayer(sim);
    int potions_before = Game::CountItem(sim, ItemID::PotionSmall);
    Entity* drop = EntitySys::SpawnItemDrop(sim, player->pos + Vector2{4.0f, 0.0f}, ItemID::PotionSmall, 1);
    ASSERT_TRUE(drop != nullptr);
    Game::Update(sim, FIXED_DT, idle);
    ASSERT_TRUE(!drop->active);
    ASSERT_TRUE(Game::CountItem(sim, ItemID::PotionSmall) == potions_before + 1);

    // Regressao 5: Level up desbloqueia skill e usar skill consome MP e inicia cooldown
    Game::SwitchClass(sim, PlayerClass::Swordsman);
    Game::AddXP(sim, 150);  // Nivel 2 -> desbloqueia Golpe Circular
    ASSERT_TRUE(sim.player_level >= 2);
    ASSERT_TRUE(sim.skills[0].unlocked);
    player = Game::GetPlayer(sim);
    int mp_before = player->mp;
    ASSERT_TRUE(Combat::PlayerUseEquippedSkill(sim, 0));
    ASSERT_TRUE(player->mp < mp_before);
    ASSERT_TRUE(sim.skills[0].cooldown_timer > 0.0f);
    return 0;
}

int TestInventoryAndDialog() {
    SimState sim{};
    Game::InitSim(sim);
    Game::NewGame(sim);

    Entity* player = Game::GetPlayer(sim);
    ASSERT_TRUE(player != nullptr);
    player->hp = 10;
    int pot_count = Game::CountItem(sim, ItemID::PotionSmall);
    ASSERT_TRUE(Game::UseInventorySlot(sim, 0));
    ASSERT_TRUE(player->hp > 10);
    ASSERT_TRUE(Game::CountItem(sim, ItemID::PotionSmall) == pot_count - 1);

    // Regressao: Dialogo longo (> 300 chars) nao causa buffer overflow
    std::string long_line(350, 'A');
    Game::StartDialogueLines(sim, {long_line}, 0);
    ASSERT_TRUE(sim.state == GameStateType::Dialog);
    InputState in{};
    in.interact_pressed = true;
    Game::Update(sim, FIXED_DT, in);  // Pula typewriter
    ASSERT_TRUE(sim.dialog.waiting_input);
    Game::Update(sim, FIXED_DT, in);  // Fecha dialogo
    ASSERT_TRUE(sim.state == GameStateType::Playing);
    return 0;
}

int TestSaveRoundtripAndCorruption() {
    SimState sim{};
    Game::InitSim(sim);
    Game::NewGame(sim);
    Game::SwitchClass(sim, PlayerClass::Archer);
    Game::AddXP(sim, 150);
    Game::AddGold(sim, 250);
    Game::SetFlag(sim, 42, true);
    sim.current_chapter = 2;

    const std::string test_dir = "/tmp";
    ASSERT_TRUE(Save::WriteSlot(sim, 0, test_dir));
    SaveSlotInfo info = Save::GetSlotInfo(0, test_dir);
    ASSERT_TRUE(info.exists && info.valid);
    ASSERT_TRUE(info.chapter == 2);
    ASSERT_TRUE(info.player_class == PlayerClass::Archer);

    SimState loaded{};
    Game::InitSim(loaded);
    ASSERT_TRUE(Save::ReadSlot(loaded, 0, test_dir));
    ASSERT_TRUE(loaded.current_chapter == 2);
    ASSERT_TRUE(loaded.player_class == PlayerClass::Archer);
    ASSERT_TRUE(loaded.gold == 300);
    ASSERT_TRUE(Game::GetFlag(loaded, 42));

    // Corromper 1 byte no arquivo e validar deteccao por CRC32
    std::string path = Save::GetSlotFilename(0, test_dir);
    FILE* f = std::fopen(path.c_str(), "r+b");
    ASSERT_TRUE(f != nullptr);
    std::fseek(f, 20, SEEK_SET);
    uint8_t byte = 0;
    ASSERT_TRUE(std::fread(&byte, 1, 1, f) == 1);
    byte ^= 0xFFu;
    std::fseek(f, 20, SEEK_SET);
    ASSERT_TRUE(std::fwrite(&byte, 1, 1, f) == 1);
    std::fclose(f);

    SaveSlotInfo bad_info = Save::GetSlotInfo(0, test_dir);
    ASSERT_TRUE(bad_info.exists && !bad_info.valid);
    ASSERT_TRUE(!Save::ReadSlot(loaded, 0, test_dir));

    // Limites invalidos
    ASSERT_TRUE(!Save::WriteSlot(sim, -1, test_dir));
    ASSERT_TRUE(!Save::ReadSlot(loaded, 99, test_dir));

    Save::DeleteSlot(0, test_dir);
    return 0;
}

}  // namespace

int main() {
    if (TestUtils() != 0) return 1;
    if (TestAssetsUV() != 0) return 1;
    if (TestMapAndMovement() != 0) return 1;
    if (TestCombatAndRegressions() != 0) return 1;
    if (TestInventoryAndDialog() != 0) return 1;
    if (TestSaveRoundtripAndCorruption() != 0) return 1;
    std::printf("ALL HEADLESS TESTS PASSED (6/6 suites, sizeof(SaveData)=%zu bytes)\n", sizeof(SaveData));
    return 0;
}

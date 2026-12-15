#include "assets.hpp"
#include "audio.hpp"
#include "combat.hpp"
#include "config.hpp"
#include "entity.hpp"
#include "game.hpp"
#include "map.hpp"
#include "particle.hpp"
#include "types.hpp"
#include "ui.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

#include "raylib.h"

namespace {

using namespace AF;

InputState PollInput() {
    InputState in{};
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    in.move_y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  in.move_y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  in.move_x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) in.move_x += 1.0f;

    in.attack_pressed    = IsKeyPressed(KEY_J) || IsKeyPressed(KEY_Z);
    in.interact_pressed  = IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
    in.cancel_pressed    = IsKeyPressed(KEY_X) || IsKeyPressed(KEY_ESCAPE);
    in.skill_pressed[0]  = IsKeyPressed(KEY_K);
    in.skill_pressed[1]  = IsKeyPressed(KEY_L);
    in.menu_prev_pressed = IsKeyPressed(KEY_Q);
    in.menu_next_pressed = IsKeyPressed(KEY_E);
    in.nav_up            = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    in.nav_down          = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    in.nav_left          = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
    in.nav_right         = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
    in.debug_toggle      = IsKeyPressed(KEY_F3);

    if (IsKeyPressed(KEY_ONE))        in.debug_class_switch = 1;
    else if (IsKeyPressed(KEY_TWO))   in.debug_class_switch = 2;
    else if (IsKeyPressed(KEY_THREE)) in.debug_class_switch = 3;
    else if (IsKeyPressed(KEY_FOUR))  in.debug_class_switch = 4;
    return in;
}

void DrawWorldAndUI(const SimState& sim, RenderTexture2D& target) {
    BeginTextureMode(target);
    ClearBackground(Color{18, 22, 30, 255});

    if (sim.state != GameStateType::Title) {
        Camera2D cam{};
        cam.target = Vector2{std::floor(sim.camera_pos.x), std::floor(sim.camera_pos.y)};
        cam.offset = Vector2{static_cast<float>(GAME_WIDTH) * 0.5f, static_cast<float>(GAME_HEIGHT) * 0.5f};
        cam.rotation = 0.0f;
        cam.zoom = 1.0f;

        // Retangulo visivel da camera (em coordenadas de mundo) para culling de tiles
        MapSys::SetCameraRect(
            sim.camera_pos.x - static_cast<float>(GAME_WIDTH) * 0.5f,
            sim.camera_pos.y - static_cast<float>(GAME_HEIGHT) * 0.5f,
            static_cast<float>(GAME_WIDTH),
            static_cast<float>(GAME_HEIGHT));

        BeginMode2D(cam);
        MapSys::DrawLayer(MapLayer::Ground);
        MapSys::DrawLayer(MapLayer::Objects);
        EntitySys::DrawAllYSorted(sim);
        MapSys::DrawLayer(MapLayer::Overhead);
        ParticleSys::DrawAll(sim);
        Combat::DrawDamageNumbers(sim);

        if (sim.debug_mode) {
            MapSys::DebugDrawOverlay();
            EntitySys::DebugDrawHitboxes(sim);
        }
        EndMode2D();
    }

    UI::Draw(sim);
    EndTextureMode();

    // Escala inteira + letterbox preto (alinhado a grade 320x180)
    BeginDrawing();
    ClearBackground(BLACK);

    int scale_x = GetScreenWidth() / GAME_WIDTH;
    int scale_y = GetScreenHeight() / GAME_HEIGHT;
    int scale = std::max(1, std::min(scale_x, scale_y));

    int render_w = GAME_WIDTH * scale;
    int render_h = GAME_HEIGHT * scale;
    int offset_x = (GetScreenWidth() - render_w) / 2;
    int offset_y = (GetScreenHeight() - render_h) / 2;

    offset_x += static_cast<int>(std::round(sim.screen_shake_offset.x)) * scale;
    offset_y += static_cast<int>(std::round(sim.screen_shake_offset.y)) * scale;

    Rectangle src = {0.0f, 0.0f, static_cast<float>(GAME_WIDTH), -static_cast<float>(GAME_HEIGHT)};
    Rectangle dst = {static_cast<float>(offset_x), static_cast<float>(offset_y),
                     static_cast<float>(render_w), static_cast<float>(render_h)};
    DrawTexturePro(target.texture, src, dst, Vector2{0.0f, 0.0f}, 0.0f, WHITE);

    if (sim.debug_mode) {
        const Entity* p = Game::GetPlayer(sim);
        DrawText(TextFormat("FPS: %d | Ent: %d | Map: %d | Pos: %.0f,%.0f",
                            GetFPS(), EntitySys::CountActive(sim), sim.current_map_id,
                            p ? p->pos.x : 0.0f, p ? p->pos.y : 0.0f),
                 10, 10, 16, LIME);
    }

    EndDrawing();
}

}  // namespace

int main() {
    AF::Utils::SeedRNG(static_cast<uint32_t>(std::time(nullptr)));

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(AF::GAME_WIDTH * AF::DEFAULT_RENDER_SCALE,
               AF::GAME_HEIGHT * AF::DEFAULT_RENDER_SCALE,
               AF::WINDOW_TITLE);
    SetExitKey(KEY_NULL);  // ESC abre o menu de pausa, nao fecha a janela!
    SetWindowMinSize(AF::GAME_WIDTH * 2, AF::GAME_HEIGHT * 2);
    SetTargetFPS(AF::TARGET_FPS);

    RenderTexture2D render_target = LoadRenderTexture(AF::GAME_WIDTH, AF::GAME_HEIGHT);
    SetTextureFilter(render_target.texture, TEXTURE_FILTER_POINT);

    AF::Audio::Init();
#ifndef AF_HEADLESS
    AF::Assets::Init();
#endif

    AF::SimState sim{};
    AF::Game::InitSim(sim);

    double prev_time = GetTime();
    double accumulator = 0.0;

    while (!WindowShouldClose() && !sim.should_quit) {
        double now = GetTime();
        double frame_time = now - prev_time;
        prev_time = now;
        if (frame_time > AF::MAX_FRAME_TIME) frame_time = AF::MAX_FRAME_TIME;
        accumulator += frame_time;

        AF::InputState input = PollInput();
        while (accumulator >= AF::FIXED_DT) {
            AF::Game::Update(sim, AF::FIXED_DT, input);
            AF::ClearInputEdgeTriggers(input);
            accumulator -= AF::FIXED_DT;
        }

        DrawWorldAndUI(sim, render_target);
    }

    AF::MapSys::Shutdown();
#ifndef AF_HEADLESS
    AF::Assets::Shutdown();
#endif
    AF::Audio::Shutdown();
    UnloadRenderTexture(render_target);
    CloseWindow();
    return 0;
}

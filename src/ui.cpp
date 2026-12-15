#include "ui.hpp"
#include "audio.hpp"
#include "data_tables.hpp"
#include "game.hpp"
#include "save.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace AF::UI {

void UpdateTitle(SimState& sim, const InputState& input) {
    constexpr int kOptionCount = 3;  // Novo Jogo, Continuar, Sair
    if (input.nav_up) {
        sim.menu.title_index = (sim.menu.title_index - 1 + kOptionCount) % kOptionCount;
        Audio::PlaySFX(SFXID::Cursor);
    }
    if (input.nav_down) {
        sim.menu.title_index = (sim.menu.title_index + 1) % kOptionCount;
        Audio::PlaySFX(SFXID::Cursor);
    }
    if (input.interact_pressed || input.attack_pressed) {
        Audio::PlaySFX(SFXID::Confirm);
        if (sim.menu.title_index == 0) {
            Game::NewGame(sim);
        } else if (sim.menu.title_index == 1) {
            if (!Save::ReadSlot(sim, 0)) {
                Game::NewGame(sim);
            }
        } else {
            sim.should_quit = true;
        }
    }
}

void UpdateDialog(SimState& sim, float dt, const InputState& input) {
    DialogBox& dlg = sim.dialog;
    if (!dlg.active || dlg.lines.empty()) {
        Game::ChangeState(sim, GameStateType::Playing);
        return;
    }

    const std::string& line = dlg.lines[static_cast<size_t>(dlg.current_line)];
    int line_len = static_cast<int>(line.size());

    if (dlg.typewriter_char < line_len) {
        if (input.interact_pressed || input.attack_pressed) {
            dlg.typewriter_char = line_len;
            dlg.waiting_input = true;
            return;
        }
        dlg.typewriter_timer += dt * DIALOG_TYPEWRITER_SPEED;
        while (dlg.typewriter_timer >= 1.0f && dlg.typewriter_char < line_len) {
            dlg.typewriter_timer -= 1.0f;
            dlg.typewriter_char++;
        }
        if (dlg.typewriter_char >= line_len) {
            dlg.waiting_input = true;
        }
        return;
    }

    dlg.waiting_input = true;
    if (input.interact_pressed || input.attack_pressed || input.cancel_pressed) {
        if (dlg.current_line + 1 < static_cast<int>(dlg.lines.size())) {
            dlg.current_line++;
            dlg.typewriter_char = 0;
            dlg.typewriter_timer = 0.0f;
            dlg.waiting_input = false;
        } else {
            dlg.active = false;
            Game::ChangeState(sim, GameStateType::Playing);
        }
    }
}

void UpdateMenu(SimState& sim, const InputState& input) {
    if (!sim.menu.active) return;

    if (input.cancel_pressed) {
        Game::ChangeState(sim, GameStateType::Playing);
        return;
    }
    if (input.menu_prev_pressed || input.nav_left) {
        int tab = (static_cast<int>(sim.menu.current_tab) - 1 + MENU_TABS) % MENU_TABS;
        sim.menu.current_tab = static_cast<MenuTab>(tab);
        sim.menu.selected_index = 0;
        Audio::PlaySFX(SFXID::Cursor);
    }
    if (input.menu_next_pressed || input.nav_right) {
        int tab = (static_cast<int>(sim.menu.current_tab) + 1) % MENU_TABS;
        sim.menu.current_tab = static_cast<MenuTab>(tab);
        sim.menu.selected_index = 0;
        Audio::PlaySFX(SFXID::Cursor);
    }

    int max_items = 1;
    switch (sim.menu.current_tab) {
        case MenuTab::Items:  max_items = INV_SLOTS; break;
        case MenuTab::Equip:  max_items = 3; break;
        case MenuTab::Skills: max_items = MAX_CLASS_SKILLS; break;
        case MenuTab::Save:   max_items = SAVE_SLOTS; break;
        case MenuTab::Config: max_items = 3; break;
    }

    if (input.nav_up) {
        sim.menu.selected_index = (sim.menu.selected_index - 1 + max_items) % max_items;
    }
    if (input.nav_down) {
        sim.menu.selected_index = (sim.menu.selected_index + 1) % max_items;
    }

    if (input.interact_pressed || input.attack_pressed) {
        if (sim.menu.current_tab == MenuTab::Items) {
            Game::UseInventorySlot(sim, sim.menu.selected_index);
        } else if (sim.menu.current_tab == MenuTab::Save) {
            if (Save::WriteSlot(sim, sim.menu.selected_index)) {
                Audio::PlaySFX(SFXID::Save);
            }
        } else if (sim.menu.current_tab == MenuTab::Config && sim.menu.selected_index == 2) {
            sim.should_quit = true;
        }
    }
}

void UpdateGameOver(SimState& sim, const InputState& input) {
    if (input.interact_pressed || input.attack_pressed || input.cancel_pressed) {
        Game::ChangeState(sim, GameStateType::Title);
    }
}

namespace {
#ifndef AF_HEADLESS
void DrawBar(int x, int y, int w, int h, int cur, int max_val, Color fill, Color bg) {
    float pct = (max_val > 0) ? Utils::Clamp(static_cast<float>(cur) / static_cast<float>(max_val), 0.0f, 1.0f) : 0.0f;
    DrawRectangle(x, y, w, h, bg);
    DrawRectangle(x, y, static_cast<int>(static_cast<float>(w) * pct), h, fill);
    DrawRectangleLines(x, y, w, h, WHITE);
}

void DrawTitle(const SimState& sim) {
    DrawRectangle(0, 0, GAME_WIDTH, GAME_HEIGHT, Color{14, 18, 28, 255});

    const char* title = "A ACADEMIA DA FRONTEIRA";
    int tw = MeasureText(title, 10);
    DrawText(title, (GAME_WIDTH - tw) / 2, 26, 10, GOLD);

    const char* sub = "RPG 2D Top-Down  |  C++17 + raylib";
    int sw = MeasureText(sub, 8);
    DrawText(sub, (GAME_WIDTH - sw) / 2, 44, 8, LIGHTGRAY);

    const char* options[3] = {"Novo Jogo", "Continuar", "Sair"};
    for (int i = 0; i < 3; ++i) {
        int y = 82 + i * 20;
        bool sel = (i == sim.menu.title_index);
        int ow = MeasureText(options[i], 10);
        DrawText(options[i], (GAME_WIDTH - ow) / 2, y, 10, sel ? YELLOW : WHITE);
        if (sel) {
            DrawText(">", (GAME_WIDTH - ow) / 2 - 12, y, 10, YELLOW);
        }
    }

    const char* hint = "Setas: Mover   Enter/Z: Confirmar";
    int hw = MeasureText(hint, 8);
    DrawText(hint, (GAME_WIDTH - hw) / 2, GAME_HEIGHT - 22, 8, GRAY);
}

void DrawHUD(const SimState& sim) {
    const Entity* player = Game::GetPlayer(sim);
    if (!player) return;

    DrawBar(6, 6, 72, 7, player->hp, player->max_hp, RED, Color{60, 0, 0, 200});
    DrawBar(6, 15, 72, 5, player->mp, player->max_mp, BLUE, Color{0, 0, 60, 200});
    DrawBar(6, 22, 72, 3, sim.player_xp, sim.xp_to_next_level, YELLOW, Color{40, 40, 0, 200});

    char buf[48];
    std::snprintf(buf, sizeof(buf), "LV %d  %s", sim.player_level, Data::GetClassDef(sim.player_class).name);
    DrawText(buf, GAME_WIDTH - MeasureText(buf, 8) - 6, 6, 8, WHITE);

    std::snprintf(buf, sizeof(buf), "G: %d", sim.gold);
    DrawText(buf, GAME_WIDTH - MeasureText(buf, 8) - 6, 16, 8, GOLD);

    const char* chap = Data::GetChapterName(sim.current_chapter);
    DrawText(chap, (GAME_WIDTH - MeasureText(chap, 8)) / 2, 6, 8, LIGHTGRAY);

    // 2 slots de habilidades equipadas (K / L)
    if (sim.player_class != PlayerClass::Apprentice) {
        const char* keys[2] = {"K", "L"};
        for (int i = 0; i < EQUIPPED_SKILL_SLOTS; ++i) {
            int x = 6 + i * 34;
            int y = GAME_HEIGHT - 22;
            DrawRectangle(x, y, 30, 16, Color{0, 0, 0, 180});
            DrawRectangleLines(x, y, 30, 16, WHITE);
            int sidx = sim.equipped_skills[static_cast<size_t>(i)];
            const SkillRuntime& rt = sim.skills[static_cast<size_t>(sidx)];
            if (rt.unlocked) {
                DrawText(keys[i], x + 4, y + 4, 8, (rt.cooldown_timer > 0.0f) ? GRAY : YELLOW);
            } else {
                DrawText("-", x + 12, y + 4, 8, DARKGRAY);
            }
        }
    }
}

void DrawDialog(const SimState& sim) {
    const DialogBox& dlg = sim.dialog;
    if (!dlg.active || dlg.lines.empty()) return;

    int bx = 4;
    int bw = GAME_WIDTH - 8;
    int bh = DIALOG_BOX_HEIGHT;
    int by = GAME_HEIGHT - bh - 4;

    DrawRectangle(bx, by, bw, bh, Color{10, 12, 20, 230});
    DrawRectangleLines(bx, by, bw, bh, WHITE);

    if (dlg.speaker_id >= 0) {
        DrawText(Data::GetNPCName(dlg.speaker_id), bx + 6, by + 5, 8, YELLOW);
    }

    const std::string& line = dlg.lines[static_cast<size_t>(dlg.current_line)];
    size_t count = std::min(static_cast<size_t>(std::max(0, dlg.typewriter_char)), line.size());
    std::string shown = line.substr(0, count);
    DrawText(shown.c_str(), bx + 6, by + 18, 8, WHITE);

    if (dlg.waiting_input && std::sin(sim.ui_blink_timer * 6.0f) > 0.0f) {
        DrawText("v", bx + bw - 12, by + bh - 12, 8, YELLOW);
    }
}

void DrawMenu(const SimState& sim) {
    DrawRectangle(0, 0, GAME_WIDTH, GAME_HEIGHT, Color{10, 12, 22, 240});

    const char* tabs[MENU_TABS] = {"Itens", "Equip", "Skills", "Save", "Config"};
    int tab_w = GAME_WIDTH / MENU_TABS;
    for (int i = 0; i < MENU_TABS; ++i) {
        bool cur = (i == static_cast<int>(sim.menu.current_tab));
        DrawRectangle(i * tab_w, 0, tab_w, 16, cur ? Color{60, 70, 100, 255} : Color{25, 28, 40, 255});
        DrawRectangleLines(i * tab_w, 0, tab_w, 16, WHITE);
        int tw = MeasureText(tabs[i], 8);
        DrawText(tabs[i], i * tab_w + (tab_w - tw) / 2, 4, 8, WHITE);
    }

    int y = 24;
    if (sim.menu.current_tab == MenuTab::Items) {
        for (int i = 0; i < 8; ++i) {
            const InventorySlot& sl = sim.inventory[static_cast<size_t>(i)];
            Color c = (i == sim.menu.selected_index) ? YELLOW : WHITE;
            char buf[64];
            if (sl.id != ItemID::None) {
                std::snprintf(buf, sizeof(buf), "%s x%u", Data::GetItemDef(sl.id).name, sl.quantity);
            } else {
                std::snprintf(buf, sizeof(buf), "- vazio -");
            }
            DrawText(buf, 12, y + i * 14, 8, c);
        }
    } else if (sim.menu.current_tab == MenuTab::Equip) {
        const char* labels[3] = {"Arma", "Armadura", "Acessorio"};
        ItemID ids[3] = {sim.equipped_weapon, sim.equipped_armor, sim.equipped_accessory};
        for (int i = 0; i < 3; ++i) {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%s: %s", labels[i], Data::GetItemDef(ids[i]).name);
            DrawText(buf, 12, y + i * 18, 8, (i == sim.menu.selected_index) ? YELLOW : WHITE);
        }
    } else if (sim.menu.current_tab == MenuTab::Skills) {
        for (int i = 0; i < MAX_CLASS_SKILLS; ++i) {
            const SkillRuntime& rt = sim.skills[static_cast<size_t>(i)];
            char buf[64];
            if (rt.id != SkillID::None && rt.unlocked) {
                const Data::SkillDef& def = Data::GetSkillDef(rt.id);
                std::snprintf(buf, sizeof(buf), "%s (MP %d)", def.name, def.mana_cost);
            } else {
                std::snprintf(buf, sizeof(buf), "Nivel %d: bloqueada", rt.level_unlocked);
            }
            DrawText(buf, 12, y + i * 18, 8, (i == sim.menu.selected_index) ? YELLOW : GRAY);
        }
    } else if (sim.menu.current_tab == MenuTab::Save) {
        for (int i = 0; i < SAVE_SLOTS; ++i) {
            SaveSlotInfo info = Save::GetSlotInfo(i);
            char buf[64];
            if (info.valid) {
                std::snprintf(buf, sizeof(buf), "Slot %d: %s Nv.%d", i + 1, Data::GetChapterName(info.chapter), info.level);
            } else if (info.exists) {
                std::snprintf(buf, sizeof(buf), "Slot %d: Corrompido", i + 1);
            } else {
                std::snprintf(buf, sizeof(buf), "Slot %d: Vazio (Enter p/ salvar)", i + 1);
            }
            DrawText(buf, 12, y + i * 20, 8, (i == sim.menu.selected_index) ? YELLOW : WHITE);
        }
    } else if (sim.menu.current_tab == MenuTab::Config) {
        const char* opts[3] = {"Musica: ON", "Efeitos: ON", "Sair do Jogo"};
        for (int i = 0; i < 3; ++i) {
            DrawText(opts[i], 12, y + i * 18, 8, (i == sim.menu.selected_index) ? YELLOW : WHITE);
        }
    }

    DrawText("Q/E: Abas  Enter/Z: Usar  X/ESC: Voltar", 8, GAME_HEIGHT - 12, 8, GRAY);
}

void DrawGameOver() {
    DrawRectangle(0, 0, GAME_WIDTH, GAME_HEIGHT, Color{40, 0, 0, 210});
    const char* t = "VOCE CAIU EM COMBATE";
    DrawText(t, (GAME_WIDTH - MeasureText(t, 10)) / 2, 70, 10, RED);
    const char* h = "Pressione ENTER para voltar ao titulo";
    DrawText(h, (GAME_WIDTH - MeasureText(h, 8)) / 2, 92, 8, LIGHTGRAY);
}
#endif
}  // namespace

void Draw(const SimState& sim) {
#ifdef AF_HEADLESS
    (void)sim;
#else
    switch (sim.state) {
        case GameStateType::Title:
            DrawTitle(sim);
            break;
        case GameStateType::Playing:
            DrawHUD(sim);
            break;
        case GameStateType::Dialog:
            DrawHUD(sim);
            DrawDialog(sim);
            break;
        case GameStateType::Menu:
            DrawHUD(sim);
            DrawMenu(sim);
            break;
        case GameStateType::GameOver:
            DrawHUD(sim);
            DrawGameOver();
            break;
        default:
            break;
    }
#endif
}

}  // namespace AF::UI

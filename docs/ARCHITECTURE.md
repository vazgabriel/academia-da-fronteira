# Arquitetura Técnica — A Academia da Fronteira

Este documento especifica a arquitetura em **C++17 Minimalista + raylib**, projetada para:
1. **Zero vazamentos e zero UB** (pools fixos, `std::array`/`std::vector` pré-alocados, ASan + UBSan).
2. **Simulação testável sem janela (`-DAF_HEADLESS`)** — roda testes em < 1 segundo sem precisar de display.
3. **Código limpo e enxuto** (~150–450 linhas por `.cpp`), aproveitando segurança de tipos do C++17 sem complexidade OOP.

---

## 1. Filosofia de C++17 Minimalista

Compilamos sempre com `-std=c++17 -fno-exceptions -fno-rtti`.

- **O que usamos:** `struct` plano com valores padrão nos membros, funções em `namespace`, `enum class`, `constexpr`, `std::array`, `std::vector` (somente no load/init ou com `reserve`), `std::string` / `std::string_view`, `std::sort`, `static_assert`, operadores inline em `Vector2` (`+`, `-`, `*`, `+=`, `-=`).
- **O que NÃO usamos:** herança de classes, `virtual`, `std::shared_ptr`, `std::unique_ptr` para entidades de gameplay, metaprogramação de templates, exceções, RTTI, `<iostream>` (usar `<cstdio>` / `std::snprintf`).

---

## 2. Separação Simulação vs. Apresentação (`AF_HEADLESS`)

```text
+-------------------------------------------------------------------------+
| CAMADA DE APRESENTAÇÃO (usa janela/GPU/áudio raylib)                    |
|  main.cpp  |  assets.cpp  |  ui.cpp (draw)  |  audio.cpp (raylib)       |
+-------------------------------------------------------------------------+
                                   |  passa InputState / lê SimState
                                   v
+-------------------------------------------------------------------------+
| CAMADA DE SIMULAÇÃO PURA (compila com -DAF_HEADLESS sem abrir janela!)  |
|  utils.cpp | data_tables.cpp | map.cpp | entity.cpp | combat.cpp        |
|  particle.cpp | dialog.cpp | save.cpp | game.cpp                        |
+-------------------------------------------------------------------------+
```

- Sob `-DAF_HEADLESS`, os métodos de renderização e áudio são no-op ou não compilados, permitindo que `tests/test_main.cpp` teste toda a lógica de simulação (movimento, colisão, combate, MP regen, knockback, drops, inventário, XP, flags, diálogos e save/load) com ASan + UBSan sem abrir janela gráfica.
- A camada de simulação **nunca** chama `IsKeyPressed`, `IsKeyDown`, `GetTime`, `Draw*` ou `LoadTexture`. Recebe `const InputState&` e `float dt`.

---

## 3. Estrutura de Diretórios

```text
academia-da-fronteira/
├── AGENTS.md                 # Regras globais e protocolo de escalação
├── build.sh / build.bat      # Build debug (ASan/UBSan) e release (estático < 32MB)
├── scripts/
│   └── check.sh              # Gate obrigatório: testes + debug + release + ldd + tamanho
├── docs/
│   ├── MASTER_PLAN.md        # Plano mestre e tarefas atômicas Tx.y
│   ├── ARCHITECTURE.md       # Este documento
│   ├── CODING_RULES.md       # Regras C++17 Minimalista e anti-patterns
│   ├── CONTENT_SPEC.md       # Schemas de mapas, diálogos, atlases, errata GDD
│   └── PROGRESS.md           # Estado vivo das tarefas e handoff
├── tools/                    # Scripts Python de build (nunca empacotados no jogo)
│   ├── gen_placeholders.py   # (T1.1) Gera atlases PNG placeholder
│   ├── build_maps.py         # (T1.2) Compila data/maps/*.json -> assets/maps/*.afmap
│   └── validate_dialogs.py   # (T3.1) Valida assets/dialogs.txt
├── data/                     # Fontes editáveis (mapas JSON/TMJ)
├── assets/                   # Assets finais/placeholder (vão no pacote ≤ 32 MB)
├── src/
│   ├── config.hpp            # Constantes numéricas (constexpr) — fonte única
│   ├── types.hpp             # Enums (enum class) e structs POD/planos — fonte única
│   ├── vec2.hpp              # Operadores e helpers inline para Vector2
│   ├── utils.hpp / .cpp      # RNG determinístico, FormatNumber, FormatTime, ColorLerp
│   ├── data_tables.hpp/.cpp  # Tabelas constexpr/const de classes, skills, itens, inimigos
│   ├── map.hpp / .cpp        # Map, colisão, portais, triggers, desenho por camada
│   ├── entity.hpp / .cpp     # Pool std::array<Entity, 256>, player, NPCs, inimigos, projéteis, drops
│   ├── combat.hpp / .cpp     # Dano, knockback, hitboxes, skills, números de dano
│   ├── particle.hpp / .cpp   # Pool std::array<Particle, 128>
│   ├── save.hpp / .cpp       # SaveData (< 4 KB), CRC32, escrita atômica, 3 slots
│   ├── audio.hpp / .cpp      # Músicas + crossfade + SFX (stub sob AF_HEADLESS)
│   ├── game.hpp / .cpp       # SimState, state machine, inventário, XP, flags, horta
│   ├── ui.hpp / .cpp         # HUD, caixa de diálogo, menu pausa, título, game over
│   └── main.cpp              # Janela, RenderTexture 320x180, InputState, fixed timestep
├── tests/
│   └── test_main.cpp         # Suíte de testes unitários headless (ASan/UBSan)
└── raylib/                   # raylib 5.0 prebuilt (include + lib/libraylib.a)
```

---

## 4. Grafo de Dependências de Headers (Estritamente Acíclico)

```text
Nível 0: config.hpp
Nível 1: types.hpp, vec2.hpp
Nível 2: utils.hpp, data_tables.hpp
Nível 3: map.hpp, entity.hpp, combat.hpp, particle.hpp, save.hpp, audio.hpp, (dialog.hpp)
Nível 4: game.hpp
Nível 5: (assets.hpp), ui.hpp, main.cpp
```

---

## 5. Contratos de Dados Canônicos (`src/types.hpp`)

- **`InputState`:** capturado **uma vez por frame de vídeo** antes do `while (accumulator >= FIXED_DT)`. Campos `*_pressed` e `nav_*` são limpos após o primeiro tick do loop (evita cliques perdidos ou duplicados).
- **`Entity`:**
  - `pos`: posição dos **pés** no mundo.
  - `move_vel` separado de `knockback_vel` (com decaimento suave a cada tick).
  - `mp_regen_accum` em `float` (evita truncamento `(int)(dt * rate) == 0`).
  - Timers dedicados: `invuln_timer`, `flash_timer`, `stun_timer`, `attack_timer`, `dash_timer`, `buff_timer`, `anim_timer`, `ai_timer`.
  - Drops usam `z_height` e `z_vel` para pulo visual sem gravidade para o sul.
- **`SkillID`:** enum class com 12 IDs globais únicos (`0..11`) + `None = -1`.
- **`SaveData`:** struct POD explicitamente empacotado, **completamente separado** de `SimState` (nunca salva `entities[256]` nem `particles`), verificado em tempo de compilação com `static_assert(sizeof(SaveData) < 4096)` (~780 bytes reais), com `magic`, `version`, `CRC32` e escrita atômica (`save_X.tmp` → `rename`).

---

## 6. Pipeline de Renderização 320×180 (Pixel-Perfect)

1. Janela criada com `FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT` (**sem** `FLAG_MSAA_4X_HINT`).
2. `RenderTexture2D` `320×180` com `TEXTURE_FILTER_POINT`.
3. Ordem de desenho dentro do `BeginTextureMode`:
   - `BeginMode2D(cam)` (com `cam.target` arredondado via `std::floor` para evitar shimmer):
     1. `Map::DrawLayer(MapLayer::Ground)`
     2. `Map::DrawLayer(MapLayer::Objects)`
     3. `Entity::DrawAll()` (**ordenado por `pos.y` crescente via `std::sort`**)
     4. `Map::DrawLayer(MapLayer::Overhead)`
     5. `Particle::DrawAll()`
     6. `Combat::DrawDamageNumbers()`
     7. Overlays de debug (`F3`)
   - `EndMode2D()`
   - `UI::Draw()` (coordenadas de tela `0..319`, `0..179`)
4. Escala inteira para a janela principal (`scale = max(1, min(win_w / 320, win_h / 180))`) + letterbox preto + screen shake em múltiplos de `scale` (alinhado à grade de pixels do jogo).

---

## 7. Build Estático e Gate de Verificação (`scripts/check.sh`)

Passamos `raylib/lib/libraylib.a` **explicitamente** na linha de comando do `g++` (nunca `-Lraylib/lib -lraylib`, que pega `libraylib.so` no Linux).

`./scripts/check.sh` executa automaticamente:
1. Validadores Python em `tools/` (quando presentes).
2. Build e execução de `tests/test_main.cpp` com `-DAF_HEADLESS -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined`.
3. Build **debug** do jogo com `-Werror -fsanitize=address,undefined`.
4. Build **release** estático com `-O2 -flto -s -Werror`.
5. Auditoria `ldd build/academia_fronteira` confirmando **ausência total de `libraylib.so`**.
6. Verificação de tamanho total (`build/academia_fronteira` + `assets/`) `≤ 32 MB`.

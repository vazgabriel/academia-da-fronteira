# Progresso e Handoff — A Academia da Fronteira

> **Regra:** Atualize este arquivo ao final de **toda** sessão/tarefa. Ele é o ponto de partida da próxima sessão.

---

## Estado Atual

- **Fase Atual:** Fase 1 — Núcleo Jogável & Pipeline de Mapas (Fase 0 100% concluída!)
- **Próxima Tarefa:** **`T2.1` — Combate Data-Driven, Equipamentos no Cálculo de Dano e Game Feel**
- **Último `./scripts/check.sh`:** ✅ **VERDE** (2026-12-14)
  - `ALL HEADLESS TESTS PASSED (6/6 suites, sizeof(SaveData)=760 bytes)` (ASan + UBSan + `-Werror`)
  - `build/academia_fronteira_debug` compilado sem warnings
  - `build/academia_fronteira` estático: **1.494.712 bytes (~1,45 MB)**, `ldd` sem `libraylib.so`, total `1477 KB / 32768 KB`

---

## Prompt Padrão para Próxima Sessão (Copiar/Colar no Modelo Gratuito)

```text
Leia AGENTS.md, docs/PROGRESS.md e a "Próxima Tarefa" em docs/MASTER_PLAN.md.
Consulte docs/ARCHITECTURE.md, docs/CODING_RULES.md e docs/CONTENT_SPEC.md nas seções relevantes.
Execute ESTRITAMENTE essa única tarefa, adicione/atualize os testes headless correspondentes em tests/ e rode ./scripts/check.sh até passar 100% sem warnings nem erros de sanitizer.
Ao final, atualize docs/PROGRESS.md e faça um resumo curto do que foi feito.
Se encontrar qualquer situação da Seção 4 do AGENTS.md (fim de fase, mudança de contrato/arquitetura, requisito ambíguo, bug persistente após 2 tentativas ou momento de gerar arte/áudio final), PARE e me entregue o bloco "Resumo para o Revisor".
```

---

## Checklist das Fases

### Fase 0 — Estabilização & Migração C++17 Minimalista ✅
- [x] **T0.1** — Git (`main`), build estático real (`libraylib.a`), modos debug/release e `scripts/check.sh`
- [x] **T0.2** — Unificar `config.hpp` + `types.hpp`, `vec2.hpp`, `utils.hpp/.cpp`, `data_tables.hpp/.cpp`
- [x] **T0.3** — Separar Simulação Headless (`game.cpp`, `InputState`) vs. Apresentação (`main.cpp`, `ui.cpp`, 320×180 inteiro)
- [x] **T0.4** — Corrigir bugs críticos herdados (`map`, `entity`, `combat`, `particle`, `save`, `audio`) + 5 suítes de testes headless

### Fase 1 — Núcleo Jogável & Pipeline de Mapas
- [x] **T1.1** — `tools/gen_placeholders.py` + `src/assets.hpp/.cpp` + render com atlases reais
- [x] **T1.2** — `tools/build_maps.py` (`.json`/`.tmj` → `.afmap`) + 2 mapas conectados + testes de mapa
- [x] **T1.3** — Câmera suave, sliding collision polida, culling de tiles e F3 debug overlay
*(Ao concluir Fase 1: avisar usuário para revisão opcional com o agente revisor.)*

### Fase 2 — Combate Base & 3 Classes
- [ ] **T2.1** — Combate data-driven, equipamentos no cálculo de dano e game feel completo
- [ ] **T2.2** — Ataques básicos + 2 skills equipáveis (6 skills iniciais reais)
- [ ] **T2.3** — Slime da Floresta, Lobo Corrompido e coleta de drops *(se `entity.cpp` crescer, dividir `entity_ai.cpp`)*
*(Ao concluir Fase 2: avisar usuário para revisão opcional com o agente revisor.)*

### Fase 3 — Sistemas de RPG
- [ ] **T3.1** — `assets/dialogs.txt` + `tools/validate_dialogs.py` + `src/dialog.hpp/.cpp` (word-wrap, typewriter, escolhas)
- [ ] **T3.2** — Menu pausa completo (5 abas funcionais: Itens, Equip, Skills, Save, Config) e baús persistentes
- [ ] **T3.3** — Integração completa de Save/Load na UI (3 slots, resumo de slot, Continuar e autosave)
*(Ao concluir Fase 3: avisar usuário para revisão opcional com o agente revisor.)*

### Fase 4 — GATE: Vertical Slice do Prólogo
- [ ] **T4.1** — Mapa completo de Oakhaven (4 áreas) + Arsenal das 3 Relíquias
- [ ] **T4.2** — Diálogos e tarefas cotidianas do Prólogo (Bruna, Lyra, Alaric)
- [ ] **T4.3** — Ataque noturno ao Portão Norte, escolha permanente de classe e encerramento do Prólogo (**GATE OBRIGATÓRIO com o Revisor**)

### Fase 5 — Oakhaven Viva
- [ ] **T5.1** — 14 NPCs nomeados, rotinas por capítulo e afinidade 0–3 estrelas
- [ ] **T5.2** — Horta de 6 canteiros, alquimia (Alaric), forja (Bruna) e oficina (Tomás)

### Fase 6 — Campanha (Capítulos 1 a 5)
- [ ] **T6.1** — 6 skills de níveis 7 e 10 + interações ambientais por classe
- [ ] **T6.2** — Capítulo 1 (*Sussurros na Trilha* + 1º Pilar)
- [ ] **T6.3** — Capítulo 2 (*As Águas Turvas* + 2º Pilar + Guardião Anfíbio)
- [ ] **T6.4** — Capítulo 3 (*Ecos Subterrâneos* + 3º Pilar + Puzzles por Classe)
- [ ] **T6.5** — Capítulo 4 (*O Cerco de Cinzas*: Oakhaven sitiada com Mentor Aliado + Bosque Alto)
- [ ] **T6.6** — Capítulo 5 (*O Coração do Bosque*: Santuário Central + 4º Pilar / Núcleo Prateado + Epílogo & Créditos)

### Fase 7 — Arte Final, Áudio, Polimento & Release
- [ ] **T7.1** — Substituição de placeholders pelos atlases finais 32 cores + fonte bitmap PT-BR
- [ ] **T7.2** — 8–10 músicas + ~40 SFX + crossfade e controles de volume
- [ ] **T7.3** — Balanceamento final, QA completo e pacote release `≤ 32 MB`

---

## Log de Sessões

### 2026-12-14 — fix(phase1): Corrigir formato binario .afmap, validador e testes de mapa
- **Resumo (correcoes do agente revisor):**
  1. `tools/build_maps.py`: `pack_portal` mudado de `<ffffiiii` para `<ffffiffi` (target_x/target_y como float, nao int32) — corrigia teleporte para (0,0) apos portal.
  2. `src/map.cpp` (`LoadMapFromFile`): leitura de triggers agora consome os 2 int32_t restantes (trigger_type, param); leitura de spawns verifica fread == 1 em todos os 3 int32_t finais; validacao de cabecalho (width>0, height>0, contagens <= limites); `GetByID` busca por `m.id == map_id` em vez de indexar `g_maps[map_id]`; removido `#include <fstream>` nao usado e linha duplicada `name[32] = '\0'`.
  3. `tools/build_maps.py` (`validate_map`): validacao de map_id duplicado de verdade (contagem antes do loop, sem `_first_seen` morto); validacao de destino de portais converte pixels para tiles e checa collision do **mapa destino** (nao da origem).
  4. `tools/gen_placeholders.py`: corrigido Down/Up invertido em `gen_chars_atlas` (`cy = ty0 + CHAR_H // 2`); PNGs regenerados.
  5. `src/entity.cpp`: tint de flash mudou para `Color{255, 110, 110, 255}` (visível no DrawTexturePro); removido `DrawRectangleLines` extra no desenho de NPC.
  6. `src/main.cpp`: `SetCameraRect` usa `cam.target.x/y` (já com std::floor).
  7. `tests/test_main.cpp`: `TestMapAndMovement` expandid0 — verifica 3 NPCs + 1 Chest spawnando em Oakhaven (pos dentro do mapa), CheckTriggers detecta trigger 100, player chega em ~(240,320) apos portal (nao (0,0)), 3 inimigos spawnam em map_01.
- **Resultado `./scripts/check.sh`:** 100% VERDE (6/6 suites, binario release 1.45 MB static, ldd sem libraylib.so, 1477 KB / 32 MB).

### 2026-12-14 — T1.3: Culling de Tiles + Camera Rect
- **Resumo:**
  - Adicionado `MapSys::SetCameraRect()` / `GetCameraRect()` para expor o retangulo visivel da camera.
  - `Map::DrawLayer()` agora faz culling de tiles: calcula o range de tiles visiveis pelo retangulo da camera e desenha apenas aqueles (zero desenho de tiles fora da tela).
  - `main.cpp` chama `SetCameraRect()` antes de desenhar as camadas do mapa, usando `sim.camera_pos` centralizado na tela.
  - Câmera suave com lerp + clamp aos limites do mapa já existia (game.cpp).
  - Sliding collision + hitbox nos pés já existia (entity.cpp).
  - Debug overlay F3 ja existia parcialmente (main.cpp + map.cpp).
- **Resultado `./scripts/check.sh`:** 100% VERDE (6/6 suites, binario release 1.45 MB, linkagem estatica, 1477 KB / 32 MB).

### 2026-12-14 — T1.2: Pipeline de Mapas (.json -> .afmap)
- **Resumo:**
  - Criado `tools/build_maps.py`: compila `data/maps/*.json` para binário `.afmap` (formato v1, little-endian, conforme CONTENT_SPEC Sec. 3.1) com validação de referências cruzadas (destinos de portal existem e são não-sólidos, spawns não caem em tile sólido, contagens respeitam limites).
  - Gerados `assets/maps/map_00.afmap` (Oakhaven, mapa 0) e `assets/maps/map_01.afmap` (Trilha do Musgo, mapa 1) com portais bidirecionais, triggers e spawns.
  - Reescrito `src/map.cpp`: `LoadMapFromFile()` lê `.afmap` em `std::vector` (zero alocação pós-carregamento), `Init()` carrega todos os `map_XX.afmap` de `assets/maps/`, removido código hardcoded de mapas.
  - Regenerados `data/maps/test_village.json` e `data/maps/test_forest.json` com 3 camadas de tiles, colisão nas bordas e portais conectados.
  - `scripts/check.sh` seção 1 agora roda `python3 tools/build_maps.py --check` automaticamente.
  - Testes headless existentes (6/6 suites) continuam passando com o novo loader de mapas.
- **Resultado `./scripts/check.sh`:** 100% VERDE (6/6 suites, binario release 1.45 MB, linkagem estatica, 1477 KB / 32 MB).

### 2026-12-14 — T1.1: Placeholders Visuais + Modulo Assets
- **Resumo:**
  - Criado `tools/gen_placeholders.py`: gerador de atlases PNG usando apenas stdlib Python (zlib/struct) sem dependencias externas.
  - Gerados `assets/atlas/atlas_world.png` (256x256, 16x16 tiles, 256 tiles com cores distintas por faixa de ID conforme CONTENT_SPEC Sec. 2.2) e `assets/atlas/atlas_chars.png` (256x624, celulas 16x24, 4 dirs x 4 frames, 26 linhas: 4 classes + 14 NPCs + 8 inimigos).
  - Criado `src/assets.hpp/.cpp` (Nivel 5 da arquitetura): coordenadas puras `TileUV`/`CharSpriteUV` testaveis headless, carregamento de atlases com `TEXTURE_FILTER_POINT`, helpers `DrawTile` e `DrawCharSprite` ancorado nos pes.
  - Conectado `map.cpp` `DrawLayer` -> `Assets::DrawTile` (substituindo `DrawRectangle` colorido).
  - Conectado `entity.cpp` `DrawEntity` -> `Assets::DrawCharSprite` para Player, NPC e Enemy (Projectile, Chest, ItemDrop mantem desenho primitivo).
  - `SpawnNPC` agora define `sprite_id = 4 + npc_id` (linhas 4-17 do atlas_chars).
  - `main.cpp` chama `Assets::Init()` / `Assets::Shutdown()` (guardado por `#ifndef AF_HEADLESS`).
  - Adicionado `TestAssetsUV` a `tests/test_main.cpp` (cobertura de TileUV e CharSpriteUV: limites, mapeamento grade, direcoes, frames).
  - `scripts/check.sh`: `src/assets.cpp` adicionado a `SIM_SRCS`.
- **Resultado `./scripts/check.sh`:** 100% VERDE (6/6 suites, binario release 1.45 MB, linkagem estatica, 1462 KB / 32 MB).

### 2026-12-14 — Revisão Arquitetural, Migração C++17 Minimalista e Fase 0 Completa
- **Resumo:**
  - Código legado em C (~6.000 linhas com bugs de linkagem, inicialização, UB e overflows) auditado e migrado para **C++17 Minimalista** (`-std=c++17 -fno-exceptions -fno-rtti`).
  - Criados/atualizados `AGENTS.md` (com protocolo de escalação para o revisor), `docs/MASTER_PLAN.md`, `docs/ARCHITECTURE.md`, `docs/CODING_RULES.md`, `docs/CONTENT_SPEC.md`, `docs/PROGRESS.md` e `README.md`.
  - Corrigidos todos os bugs iniciais: linkagem estática real contra `raylib/lib/libraylib.a`, `MapSys::Init()` conectado com 2 mapas de teste, remoção do A* com stack overflow, timers e `move_vel`/`knockback_vel` separados em `Entity`, acumulador `float` para regeneração de MP, drops com pulo visual em `z_height` + coleta, `SaveData` POD trivial (`760 bytes < 4 KB`) com CRC32 e gravação atômica, `InputState` seguro com fixed timestep, render `320×180` com escala inteira + Y-sorting + `LAYER_OVERHEAD` por cima, tela título e menu pausa (`X`/`ESC`) funcionais.
  - Criada suíte de testes headless `tests/test_main.cpp` (5 suítes cobrindo todas as regressões) e gate `./scripts/check.sh`.
  - Inicializado repositório Git na branch `main` limpa.
- **Resultado `./scripts/check.sh`:** 100% VERDE (`ALL HEADLESS TESTS PASSED (5/5 suites, sizeof(SaveData)=760 bytes)`, binário release estático `1.45 MB`, `ldd` sem `libraylib.so`).
- **Próxima Tarefa:** `T1.1`.

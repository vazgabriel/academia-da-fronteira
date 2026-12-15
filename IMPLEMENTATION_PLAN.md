# Plano de Implementação — A Academia da Fronteira

Baseado no GDD v1.0 (PDF extraído em 14/12/2026)

---

## Visão Geral do Projeto

| Aspecto | Detalhe |
|---------|---------|
| **Gênero** | RPG 2D Top-Down Linear (Ação/Tático) |
| **Tecnologia** | C99/C11 + raylib (Zero Engine) |
| **Resolução** | 320×180 px (escala inteira 16:9) |
| **Orçamento** | ≤ 32 MB disco (alvo: 8–16 MB) |
| **Estrutura** | Prólogo + 5 Capítulos lineares |
| **Classes** | Espadachim, Arqueiro, Mago (escolha no Prólogo) |
| **Hub** | Guarnição de Oakhaven (~14 NPCs nomeados) |

---

## Cronograma de 12 Semanas (5 Milestones)

### ✅ Milestone 1 — Núcleo Jogável (Semanas 1–2)
**Objetivo**: Build funcional com movimento, câmera, colisão e render target escalado.

#### Semana 1: Setup & Render Pipeline
- [ ] Configurar `build.sh` / `build.bat` (gcc/clang + raylib estático)
- [ ] Inicializar janela 1280×720 (4× escala) com `RenderTexture2D` 320×180
- [ ] Loop principal com **fixed timestep** (60 FPS lógica, render interpolado)
- [ ] Carregar `atlas_world.png` e `font_pixel.png` (bitmap font)
- [ ] Sistema de debug: FPS, coordenadas, bounds de colisão (tecla F3)

#### Semana 2: Movimento & Colisão
- [ ] Movimento 8-direções com velocidade normalizada na diagonal (×0.7071f)
- [ ] **Sliding collision** contra tiles sólidos (resolução por eixo separado)
- [ ] Câmera suave seguindo jogador (lerp + deadzone central)
- [ ] Mapa de teste 30×30 tiles (Tiled → export binário/JSON enxuto)
- [ ] Sistema de portais/transição entre mapas (trigger rectangles)

**Entregável**: Executável < 1 MB, jogador anda pela vila de teste, colisão sólida, câmera suave.

---

### ✅ Milestone 2 — Combate & Protótipo das 3 Classes (Semanas 3–4)
**Objetivo**: Pool de entidades, hitbox/hurtbox, inimigos básicos, 3 classes jogáveis.

#### Semana 3: Entity Pool & Combate Base
- [ ] `memory.c`: Arena allocator (permanente + por mapa/level)
- [ ] `entity.c`: Pool fixo `MAX_ENTITIES 256` (player, NPCs, inimigos, projéteis)
- [ ] Structs: `Entity`, `Hitbox`, `Hurtbox`, `DamageInfo`
- [ ] Sistema de **hitstop** (40 ms), **screen shake** (1–2 px), **flash branco** no sprite
- [ ] Números de dano flutuantes (pool de 32, fade-out + movimento vertical)
- [ ] Inimigos base: **Slime da Floresta** (melee simples) + **Lobo Corrompido** (investida)

#### Semana 4: 3 Classes & Habilidades
- [ ] `combat.c`: Cálculo de dano, atributos por classe, cooldowns, mana/vigor
- [ ] **Espadachim**: Golpe básico melee → Habilidades: Golpe Circular, Postura Ferro, Investida, Lâmina Lunar
- [ ] **Arqueiro**: Projétil básico → Habilidades: Disparo Triplo, Passo Ágil, Armadilha Vinhas, Flecha Perfurante
- [ ] **Mago**: Projétil teleguiado leve → Habilidades: Faísca Arcana, Onda Choque, Prisão Gélida, Tempestade Estelar
- [ ] Debug: Troca de classe em tempo real (tecla 1/2/3) para calibração
- [ ] Interações de mapa por classe (rochas, alavancas, braseiros, obeliscos)

**Entregável**: Combate fluido com 3 classes distintas, 2 inimigos, feedback visual/sonoro completo.

---

### ✅ Milestone 3 — Diálogos, Inventário & Save System (Semanas 5–6)
**Objetivo**: Sistema narrativo, inventário, persistência binária compacta.

#### Semana 5: UI & Diálogos
- [ ] `ui.c`: Caixa de diálogo estilo RPG (margens, fonte bitmap, word-wrap)
- [ ] Efeito **máquina de escrever** (chars/frame configurável, skip com botão)
- [ ] `dialogs.txt`: Formato `ID|SPEAKER|TEXT` + condicionais por `story_flags`
- [ ] Interação NPC: `A` para falar, setas para escolhas (sim/não, ramificações)
- [ ] HUD: HP/MP/Vigor barras, nível, ouro, mini-mapa opcional

#### Semana 6: Inventário & Save
- [ ] Inventário: Grid 4×8 (32 slots), stacks até 99, categorias (Consumíveis, Chaves, Materiais, Equipamentos)
- [ ] Uso de itens: poções (cura/mana), chaves (portas), materiais (forja)
- [ ] `save.c`: Serialização binária `GameState` → `save_0/1/2.dat` (< 4 KB)
  - Campos: pos, capítulo, classe, nível, XP, ouro, inventário, `story_flags[512]`, `npc_affinity[16]`, baús abertos
- [ ] Menu pausa: Continuar, Salvar, Carregar, Configurações, Sair
- [ ] 3 slots de save + autosave ao mudar de mapa/capítulo

**Entregável**: Jogo salvável/carregável, diálogos funcionais, inventário operacional.

---

### ✅ Milestone 4 — Vila & 5 Capítulos (Semanas 7–10)
**Objetivo**: Conteúdo completo — mapas, história, rotinas NPCs, horta.

#### Semana 7: Mapas Definitivos (Tiled → Binário)
- [ ] **Oakhaven** (hub único, 4 áreas interconectadas)
- [ ] **Cap. 1**: Trilha do Musgo + Primeiro Pilar
- [ ] **Cap. 2**: Pântano de Salgueiro + Segundo Pilar
- [ ] **Cap. 3**: Minas de Ferro-Velho + Terceiro Pilar (puzzles por classe)
- [ ] **Cap. 4**: Oakhaven sitiada + Bosque Alto
- [ ] **Cap. 5**: Santuário Central (Quarto Pilar)
- [ ] Colisão, portais, triggers de evento, spawn points de inimigos por capítulo

#### Semana 8: Narrativa & Flags
- [ ] Escrever todos os diálogos em `dialogs.txt` (IDs organizados por capítulo/área)
- [ ] `story_flags`: baús, quests, diálogos vistos, Pilares restaurados
- [ ] Progressão de capítulo: `capitulo_atual++` ao completar objetivo principal
- [ ] Cutscenes simples: camera pan, texto, fade in/out, controle de input

#### Semana 9: Rotinas de Vila (Harvest Moon)
- [ ] **14 NPCs nomeados** com rotinas por capítulo (horários: manhã/tarde/noite)
- [ ] `npc_affinity[16]`: 0–3 estrelas (conversa pós-evento + itens perdidos → +estrela)
- [ ] Recompensas: descontos na forja (Bruna), diálogos exclusivos no final
- [ ] **Horta de Ervas**: 6 canteiros, plantio de sementes, crescimento ao avançar capítulo/dormir
- [ ] Colheita → fabricação poções cura/mana gratuitas (Alquimia no Boticário)

#### Semana 10: Mentores & Classes
- [ ] **Comandante Vane** (Espadachim): treino no Pátio, desbloqueia habilidades
- [ ] **Caçadora Lyra** (Arqueiro): treino no Portão Norte, rastreamento
- [ ] **Mestre Alaric** (Mago): Biblioteca, leitura de runas, identificação
- [ ] Escolha de classe no Prólogo: 3 relíquias no arsenal → muda `player_class` permanentemente
- [ ] Árvore linear de 4 habilidades (níveis 2, 4, 7, 10)

**Entregável**: Jogo completo jogável do Prólogo ao Capítulo 5, vila viva, 3 classes, save/load.

---

### ✅ Milestone 5 — Polimento, Áudio & Build Final (Semanas 11–12)
**Objetivo**: Build otimizado < 32 MB, áudio, partículas, balanceamento.

#### Semana 11: Áudio & Partículas
- [ ] **Músicas**: 8–10 tracks `.xm`/`.mod` (tracker) ou `.ogg` mono 22 kHz (~2–6 MB)
- [ ] **SFX**: ~40 efeitos `.wav` 16-bit mono / `.ogg` (passos, golpes, magia, UI) via sfxr
- [ ] `audio.c`: Music stream (loop), Sound pool (play/pitch/volume), crossfade entre mapas
- [ ] Partículas simples: folhas (floresta), faíscas (magia), poeira (passos), hit sparks
- [ ] Transições de tela: fade in/out (0.3s), wipe entre capítulos

#### Semana 12: Balanceamento & Otimização
- [ ] Curvas de XP: nível 1→10 (fórmula exponencial suave)
- [ ] Balance dano/HP inimigos por capítulo (planilha → constants.h)
- [ ] Otimização: `-O2 -s -flto` (strip symbols), link estático raylib
- [ ] Texture atlases: 2–3 PNGs indexados 32 cores (paleta fixa)
- [ ] Build final: medir tamanho, comprimir assets se necessário
- [ ] Testes completos: 3 saves, 3 classes, todos capítulos, 0 memory leaks (valgrind)
- [ ] `build.sh` gera `academia_fronteira` (Linux) + `academia_fronteira.exe` (Windows cross-compile)

**Entregável**: **Build final < 32 MB**, jogável do início ao fim, 3 classes, áudio completo.

---

## Estrutura de Arquivos (src/)

```
src/
├── main.c              # Entry point, fixed timestep, game loop
├── game.h / game.c     # GameState, state machine (MENU, PLAYING, DIALOG, PAUSED, CUTSCENE)
├── memory.h / memory.c # Arena allocator (permanent + frame/map)
├── map.h / map.c       # Tilemap loading, collision, portals, triggers
├── entity.h / entity.c # Entity pool, update/draw, AI states
├── combat.h / combat.c # Damage calc, hitboxes, class skills, projectiles
├── ui.h / ui.c         # Dialog box, HUD, menus, inventory, typewriter
├── save.h / save.c     # Binary serialization, 3 slots
├── audio.h / audio.c   # Music/SFX manager, crossfade
├── particle.h / particle.c # Simple particle system
└── utils.h / utils.c   # Math helpers, string pool, RNG
```

## Structs Principais (game.h)

```c
// Tipos de entidade
typedef enum { ENT_NONE, ENT_PLAYER, ENT_NPC, ENT_ENEMY, ENT_PROJECTILE, ENT_CHEST, ENT_ITEM_DROP } EntityType;

// Classes do jogador
typedef enum { CLASS_APPRENTICE, CLASS_SWORDSMAN, CLASS_ARCHER, CLASS_MAGE } PlayerClass;

// Estados do jogo
typedef enum { STATE_BOOT, STATE_TITLE, STATE_PLAYING, STATE_DIALOG, STATE_MENU, STATE_CUTSCENE, STATE_GAMEOVER } GameStateType;

// Entidade genérica (pool fixo)
typedef struct {
    bool active;
    EntityType type;
    Vector2 pos, vel;
    Rectangle hitbox, hurtbox;
    int hp, max_hp;
    int mp, max_mp;
    int sprite_id, anim_frame;
    int facing_dir;        // 0:down, 1:up, 2:left, 3:right
    float state_timer;     // invuln, anim, AI
    int ai_state;
    int class_specific;    // dados extra por classe/inimigo
} Entity;

// Estado global do jogo (serializável)
#define MAX_ENTITIES 256
#define MAX_FLAGS    512
#define MAX_NPCS     16
#define INV_SLOTS    32

typedef struct {
    GameStateType state;
    int current_chapter;       // 0=Prologo, 1..5
    PlayerClass player_class;
    int player_level, player_xp, xp_to_next;
    int gold;
    Vector2 player_pos;
    int current_map_id;
    Entity entities[MAX_ENTITIES];
    uint8_t story_flags[MAX_FLAGS];
    uint8_t npc_affinity[MAX_NPCS];
    uint8_t opened_chests[32];
    InventorySlot inventory[INV_SLOTS];
    int equipped_weapon, equipped_armor;
    int herb_garden[6];        // 0=vazio, 1..6=estágio crescimento, 7=pronto
    float playtime_seconds;
} GameState;
```

## Formatos de Assets

| Asset | Formato | Detalhes |
|-------|---------|----------|
| Tilesets | PNG (atlas_world.png) | 16×16, paleta 32 cores indexada |
| Personagens | PNG (atlas_chars.png) | 16×24, 4 dirs × 4 frames walk + attack + idle |
| Fonte | PNG (font_pixel.png) | Bitmap font monoespaçada 8×8 ou 6×10 |
| Mapas | Binário custom / JSON enxuto | Tiled → export: camadas, colisão, objects(triggers, spawns) |
| Diálogos | `dialogs.txt` | `ID|SPEAKER|TEXT|CONDITION|CHOICES` |
| Músicas | `.xm` / `.mod` / `.ogg` | 8–10 tracks, loop points |
| SFX | `.wav` 16-bit mono / `.ogg` | ~40 arquivos, curtos |

## Ferramentas de Build

```bash
# build.sh (Linux/macOS)
cc -std=c11 -O2 -flto -s -Iinclude src/*.c -o academia_fronteira \
    -lraylib -lGL -lm -lpthread -ldl -lrt

# build.bat (Windows cross-compile via MinGW)
x86_64-w64-mingw32-gcc -std=c11 -O2 -flto -s -Iinclude src/*.c -o academia_fronteira.exe \
    -lraylib -lopengl32 -lgdi32 -lwinmm
```

## Riscos & Mitigações

| Risco | Probabilidade | Impacto | Mitigação |
|-------|---------------|---------|-----------|
| Tamanho > 32 MB | Média | Alto | Atlas 32 cores, tracker music, strip symbols, `-flto` |
| Combate "floaty" | Alta | Médio | Hitstop, screen shake, flash, números dano — testar cedo |
| Escopo cresce (feature creep) | Alta | Alto | **Travar escopo no Milestone 1**; nada novo após M4 |
| Bugs de save/load | Média | Alto | Testar 3 slots a cada milestone; versionar save (magic number) |
| Performance em mapas grandes | Baixa | Médio | Pool fixo, broad-phase simples, culling por camera rect |

---

## Próximos Passos Imediatos

1. **Criar estrutura de pastas** (`src/`, `assets/`, `build.sh`)
2. **Baixar/compilar raylib estática** (5.0+)
3. **Escrever `main.c` + `game.c`** com fixed timestep + render target 320×180
4. **Criar atlas de teste** (tiles 16×16, player 16×24) — pode ser placeholders
5. **Mapa de teste 30×30 no Tiled** → export JSON → conversor para binário
6. **Rodar primeiro build** e validar movimento + colisão + câmera

---

## Referências Técnicas

- [raylib Cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html)
- [Fixed Timestep Game Loop](https://gafferongames.com/post/fix_your_timestep/)
- [Sliding Collision](https://www.gamedeveloper.com/programming/collision-detection-for-dummies)
- [Arena Allocator](https://www.gingerbill.org/article/2019/02/08/memory-allocation-strategies-002/)
- [Tiled Map Export](https://doc.mapeditor.org/en/stable/reference/json-map-format/)

---

*Documento gerado em 14/12/2026 baseado no GDD v1.0 "A Academia da Fronteira"*
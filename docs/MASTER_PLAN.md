# Plano Mestre de Desenvolvimento — A Academia da Fronteira

> **Status:** Fonte única de verdade em **C++17 Minimalista + raylib** (substitui `IMPLEMENTATION_PLAN.md` e `docs/DECISIONS_AND_PLAN.md`).  
> **Base:** GDD v1.0 + Auditoria Técnica + Migração limpa da Fase 0.  
> **Estratégia:** Fundação C++17 Testável (Fase 0 concluída!) → Núcleo & Mapas → Combate & 3 Classes → Sistemas de RPG → **GATE: Vertical Slice do Prólogo** → Vila Viva & 5 Capítulos → Polimento & Release `< 32 MB`.

---

## 1. Filosofia de Execução

1. **Vertical Slice antes de Volume:** Entregamos o **Prólogo completo jogável** (Fase 4) antes de produzir os 5 capítulos, validando todo o pipeline de ponta a ponta.
2. **Simulação Headless Testável (`-DAF_HEADLESS`):** Toda regra de jogo roda sem abrir janela e é verificada por `./scripts/check.sh` sob ASan + UBSan + `-Werror`.
3. **C++17 Minimalista (Estilo Indie):** Usamos o que previne bugs (`std::array`, `std::vector`, `std::string`, `enum class`, `constexpr`, operadores de `Vector2`, `std::sort`) e proibimos bloat OOP (sem herança, sem `virtual`, sem exceções, sem RTTI).
4. **Dados fora do Código:** Mapas (`.afmap`), diálogos (`dialogs.txt`) e tabelas são orientados a dados e validados em build-time via Python (`tools/`).
5. **Tarefas Atômicas (`Tx.y`) + Bate-e-Volta com Revisor:** 1 tarefa por sessão. Ao fechar cada fase (ou em decisões maiores), o agente pausa e sugere revisão pelo agente revisor.

---

## 2. Mapa das Fases e Gates

| Fase | Nome | Objetivo Principal | Gate de Saída |
|---|---|---|---|
| **Fase 0** | ✅ Estabilização & Migração C++17 | Migrar para C++17 Minimalista, corrigir build estático, eliminar bugs iniciais, separar Simulação vs. Render, criar `tests/` headless, `./scripts/check.sh` e Git. | `./scripts/check.sh` verde (0 warnings, ASan/UBSan limpo, linkagem 100% estática, branch `main` limpa). |
| **Fase 1** | Núcleo Jogável & Pipeline de Mapas | Placeholders visuais (`tools/gen_placeholders.py`), pipeline `.json/.tmj → .afmap`, 2 mapas conectados, movimento 8-dir, câmera suave, Y-sorting, F3 debug. | Jogador anda entre 2 mapas reais com sprites placeholder, colisão sliding, overhead por cima do player e testes de física verdes. *(Recomendado: revisão rápida)* |
| **Fase 2** | Combate Base & 3 Classes | Tabelas data-driven completas, ataques básicos + 2 skills equipáveis por classe (6 skills iniciais reais), Slime e Lobo Corrompido, game feel completo e coleta de drops. | As 3 classes derrotam Slime e Lobo com hitstop/shake/flash/números de dano; testes headless verdes. *(Recomendado: revisão rápida)* |
| **Fase 3** | Sistemas de RPG (Diálogo, Inventário, Save) | `dialogs.txt` com word-wrap/typewriter/escolhas, inventário/equipamento/baús funcionais, menu pausa completo e 3 slots de save conectados na UI. | Salvar em qualquer slot, fechar o jogo, reabrir e restaurar estado exato; `validate_dialogs.py` e testes de save/dialog verdes. *(Recomendado: revisão rápida)* |
| **Fase 4** | **GATE: Vertical Slice do Prólogo** | Oakhaven (4 áreas) + Arsenal das 3 Relíquias + tarefas cotidianas (Bruna/Lyra/Alaric) + ataque noturno ao Portão Norte + escolha permanente de classe + encerramento do Prólogo. | **Prólogo 100% jogável do início ao fim** com qualquer das 3 classes sem debug. **GATE OBRIGATÓRIO com o usuário + revisor antes da Fase 5.** |
| **Fase 5** | Oakhaven Viva (Pilar Harvest Moon) | 14 NPCs nomeados com rotinas por capítulo, afinidade 0–3 estrelas, horta de 6 canteiros, forja (Bruna), oficina (Tomás) e boticário (Alaric). | Vila reage a `current_chapter`, horta cresce e gera poções, afinidade desbloqueia descontos/eventos. |
| **Fase 6** | Campanha Completa (Capítulos 1 a 5) | 6 skills de níveis 7 e 10, interações ambientais por classe, ~12–15 mapas dos Capítulos 1–5, chefes e epílogo/créditos. | Campanha jogável do Prólogo aos Créditos com cada uma das 3 classes. |
| **Fase 7** | Arte Final, Áudio, Polimento & Release | Atlases finais 32 cores + fonte bitmap PT-BR, 8–10 músicas `.xm/.ogg`, ~40 SFX, partículas/clima, balanceamento e empacotamento `≤ 32 MB`. | Pacote final `≤ 32 MB` (alvo 8–16 MB), 0 vazamentos, playthrough completo aprovado. |

---

## 3. Lista Detalhada de Tarefas Atômicas

### Fase 0 — Estabilização & Migração C++17 (CONCLUÍDA)

- [x] **T0.1 — Git, Build C++17 Estático e `scripts/check.sh`**
- [x] **T0.2 — Unificar `config.hpp` + `types.hpp`, `vec2.hpp`, `utils.hpp/.cpp` e `data_tables.hpp/.cpp`**
- [x] **T0.3 — Separar Simulação Headless (`game.cpp`) vs. Apresentação (`main.cpp`, `ui.cpp`) com `InputState` e 320×180 inteiro**
- [x] **T0.4 — Corrigir bugs críticos herdados (`map`, `entity`, `combat`, `particle`, `save`, `audio`) e suíte `tests/test_main.cpp` verde**

---

### Fase 1 — Núcleo Jogável & Pipeline de Mapas

- [ ] **T1.1 — Gerador de Placeholders Visuais + Módulo `src/assets.hpp/.cpp`**
  - Criar `tools/gen_placeholders.py` (usando apenas Python stdlib ou `zlib`/`struct` para gerar PNGs sem dependências externas!) gerando `assets/atlas/atlas_world.png` (`256×256`, tiles `16×16`) e `assets/atlas/atlas_chars.png` (`256×624`, personagens `16×24` em 4 dirs × 4 frames) seguindo `docs/CONTENT_SPEC.md`.
  - Criar `src/assets.hpp/.cpp` carregando os atlases com `TEXTURE_FILTER_POINT` e fornecendo helpers de desenho (`Assets::DrawTile`, `Assets::DrawCharSprite`).
  - Conectar `Map::DrawLayer` e `Entity::DrawAll` aos atlases reais (com fallback colorido se algum arquivo faltar).
  - **DoD:** Jogo renderiza mapa e personagens a partir dos PNGs reais em `320×180` nítido e `./scripts/check.sh` passa 100%.

- [ ] **T1.2 — Pipeline de Mapas (`data/maps/*.json` → `assets/maps/*.afmap`) e Validador**
  - Criar `tools/build_maps.py` compilando mapas legíveis em `data/maps/*.json` (ou export `.tmj` do Tiled) para binário `.afmap` v1 conforme `docs/CONTENT_SPEC.md`, validando dimensões, destinos de portais não-sólidos, spawns válidos e limites.
  - Implementar loader binário enxuto em `src/map.cpp` (carrega `.afmap` em `std::vector`, zero alocação depois de carregado).
  - Criar 2 mapas de teste conectados (`data/maps/test_village.json` e `data/maps/test_forest.json`, `30×30` cada) com portais bidirecionais.
  - Adicionar `python3 tools/build_maps.py --check` no `./scripts/check.sh` e testes de loader/portal em `tests/`.
  - **DoD:** `./scripts/check.sh` valida os mapas e passa testes headless de carga binária, colisão e portais.

- [ ] **T1.3 — Câmera Suave, Sliding Collision Polida, Y-Sorting e Debug Overlay (F3)**
  - Refinar câmera em `main.cpp`/`game.cpp` com `lerp` suave, clamp aos limites do mapa e snap de pixel inteiro (`floorf`) para zero shimmer.
  - Garantir hitbox nos pés (`10×8 px` alinhada à base do sprite `16×24`) com sliding collision suave em quinas.
  - Adicionar culling de tiles pelo retângulo visível da câmera em `Map::DrawLayer`.
  - Completar debug overlay `F3` (toggle): FPS, mapa, coordenadas, entidades ativas, hitboxes, hurtboxes, portais e triggers.
  - **DoD:** Jogador navega entre os 2 mapas de teste com câmera suave, passa atrás/frente de copas de árvores (`LAYER_OVERHEAD`) e `tests/` valida movimento diagonal, sliding e transição de portal.

---

### Fase 2 — Combate Base & As 3 Classes

- [ ] **T2.1 — Combate Data-Driven, Equipamentos no Cálculo de Dano e Game Feel**
  - Expandir `src/data_tables.cpp` com atributos reais de armas/armaduras (ATK/DEF bônus) e conectá-los em `Combat::GetPlayerAttack` / `Combat::GetPlayerDefense`.
  - Garantir hitstop (`40 ms`), screen shake proporcional em pixels de jogo, flash branco, partículas de impacto e números de dano flutuantes funcionando tanto no jogador quanto nos inimigos.
  - **DoD:** Testes headless em `tests/` verificam que equipar arma/armadura altera dano real, crítico funciona, invulnerabilidade bloqueia dano consecutivo e knockback empurra inimigo.

- [ ] **T2.2 — Ataques Básicos + 2 Skills Equipáveis (6 Skills Iniciais Reais)**
  - Implementar ataques básicos distintos e polidos para Aprendiz (bastão), Espadachim (arco frontal melee), Arqueiro (flecha rápida) e Mago (projétil arcano leve).
  - Implementar sistema de **2 habilidades ativas equipadas** (`K` e `L`) consumindo MP e cooldown reais.
  - Implementar as **2 primeiras skills de cada classe** (níveis 2 e 4) com comportamento completo:
    - Espadachim: *Golpe Circular* (AoE) + *Postura de Ferro* (reduz 50% do dano frontal enquanto `buff_timer > 0`).
    - Arqueiro: *Disparo Triplo* (3 flechas em leque) + *Passo Ágil* (dash para trás com invuln real).
    - Mago: *Faísca Arcana* (projétil com `ProjEffect::Homing` real no update de projétil) + *Onda de Choque* (empurra inimigos próximos).
  - **DoD:** Testes headless validam cada uma das 6 skills (MP, cooldown, efeito real, homing, buff de redução de dano, dash).

- [ ] **T2.3 — Inimigos Base (Slime da Floresta e Lobo Corrompido) e Drops Coletáveis**
  - Implementar comportamentos distintos para `EnemyType::Slime` (persegue com pequenos impulsos periódicos) e `EnemyType::Wolf` (telegraph breve → investida rápida em linha reta → recuperação).
  - Garantir spawn por mapa de teste com drops reais coletáveis ao encostar (com pulo visual em eixo `z_height` sem gravidade top-down errada).
  - **DoD:** Cada classe derrota Slimes e Lobos na arena de teste; testes headless validam IA do Slime/Lobo, morte, XP, ouro e coleta de drop.

---

### Fase 3 — Sistemas de RPG (Diálogos, Inventário, Flags e Save)

- [ ] **T3.1 — Parser de `assets/dialogs.txt`, Validador Python, Word-Wrap e Escolhas**
  - Criar `assets/dialogs.txt` (UTF-8 conforme `docs/CONTENT_SPEC.md`) e `tools/validate_dialogs.py` (integrado no `./scripts/check.sh`).
  - Criar `src/dialog.hpp/.cpp`: carrega diálogos por chave textual, faz word-wrap automático para `320×180` (~46 chars × 3 linhas), suporta múltiplas páginas, typewriter com skip e escolhas que disparam ações (`SET_FLAG`, `GIVE_ITEM`, `CHOOSE_CLASS`, `HEAL_FULL`, etc.).
  - **DoD:** Diálogos longos quebram linha perfeitamente em `320×180`, escolhas executam ações reais, `validate_dialogs.py` e testes headless passam.

- [ ] **T3.2 — Inventário Operacional, Equipamentos, Skills e Baús Persistentes**
  - Conectar todas as ações das 5 abas do menu de pausa (`Itens`: usar poções; `Equip`: equipar armas/armaduras do inventário; `Skills`: equipar 2 skills nos slots `K`/`L`; `Save`: salvar/carregar nos 3 slots; `Config`: volume/tela cheia).
  - Implementar baús persistentes usando `opened_chests` bitfield e tabela de loot real.
  - **DoD:** Jogador abre baú, usa poção, equipa espada, troca skill equipada, recarrega mapa e baú segue aberto; testes headless cobrem todos os fluxos.

- [ ] **T3.3 — Integração Completa de Save/Load na UI e Autosave**
  - Conectar `Continuar` na tela título (mostrando os 3 slots ou carregando último slot usado), salvar/carregar/apagar no menu de pausa e autosave ao trocar de capítulo.
  - Exibir resumo seguro de cada slot (Capítulo, Classe, Nível, Tempo jogado) via `Save::GetSlotInfo`.
  - **DoD:** Salvar → fechar processo → reabrir → carregar restaura estado exato; testes headless validam 3 slots, escrita atômica e rejeição de arquivo corrompido.

---

### Fase 4 — GATE: Vertical Slice do Prólogo (*O Dia da Prova*)

> **Objetivo:** Provar que o jogo é divertido, estável e completo em pequena escala antes de produzir os 5 capítulos. **Chamar o agente revisor ao concluir esta fase!**

- [ ] **T4.1 — Mapa de Oakhaven (4 Áreas) + Arsenal das 3 Relíquias**
  - Construir `data/maps/oakhaven.json` (Pátio da Academia + alojamento/cama, Forja & Oficina, Boticário & Biblioteca, Portão Norte & Horta de 6 canteiros) e `data/maps/oakhaven_arsenal.json`.
  - **DoD:** Oakhaven navegável, validado por `build_maps.py`, portais bidirecionais funcionando.

- [ ] **T4.2 — Narrativa do Prólogo e Tarefas Cotidianas**
  - Escrever diálogos do Prólogo em `assets/dialogs.txt` para Vane, Bruna, Lyra, Alaric e moradores.
  - Implementar as 3 tarefas cotidianas via `story_flags` (`0..49`) e transição de entardecer/noite ao concluir as três.
  - **DoD:** Tarefas completáveis em qualquer ordem; NPCs atualizam falas conforme o progresso.

- [ ] **T4.3 — Clímax do Prólogo: Escolha de Classe e Defesa do Portão Norte**
  - Implementar escolha das 3 relíquias no Arsenal (*Lâmina da Guarda*, *Arco de Teixo*, *Tomo Rachado*) com diálogo de confirmação e mudança permanente de classe.
  - Implementar batalha de defesa no Portão Norte (onda controlada de Slimes + Lobo Corrompido) e transição para `current_chapter = 1` + autosave.
  - **DoD (GATE):** Prólogo jogável do início ao fim com Espadachim, Arqueiro e Mago sem teclas de debug. **Pausar e revisar com o usuário + agente revisor antes da Fase 5.**

---

### Fase 5 — Oakhaven Viva (Pilar Harvest Moon)

- [ ] **T5.1 — 14 NPCs Nomeados, Rotinas por Capítulo e Afinidade (0–3 Estrelas)**
  - Cadastrar os 14 moradores (`npc_id 0..13`) com rotinas/diálogos variando por `current_chapter` (`0..5`), entrega de itens perdidos e aumento de afinidade (`0..3`) com descontos.
- [ ] **T5.2 — Horta de Ervas (6 Canteiros), Boticário, Forja e Oficina**
  - Plantar sementes nos 6 canteiros, crescer ao dormir na cama ou avançar capítulo, colher ervas e fabricar poções gratuitas no Boticário (Alaric), evoluir equipamento na Forja (Bruna) e comprar utilitários na Oficina (Tomás).

---

### Fase 6 — Campanha Completa (Capítulos 1 a 5)

- [ ] **T6.1 — 6 Skills Restantes (Níveis 7 e 10) + Interações Ambientais por Classe**
  - *Investida*, *Lâmina Lunar*, *Armadilha de Vinhas*, *Flecha Perfurante*, *Prisão Gélida*, *Tempestade Estelar*.
  - Interações no mapa: rochas/blocos (Espadachim), alvos/alavancas distantes (Arqueiro), braseiros/obeliscos rúnicos (Mago) persistidos em `story_flags[400..479]`.
- [ ] **T6.2 — Capítulo 1 (*Sussurros na Trilha* + 1º Pilar)**
- [ ] **T6.3 — Capítulo 2 (*As Águas Turvas* + 2º Pilar + Guardião Anfíbio)**
- [ ] **T6.4 — Capítulo 3 (*Ecos Subterrâneos* + 3º Pilar + Puzzles por Classe)**
- [ ] **T6.5 — Capítulo 4 (*O Cerco de Cinzas*: Oakhaven sitiada com Mentor Aliado + Bosque Alto)**
- [ ] **T6.6 — Capítulo 5 (*O Coração do Bosque*: Santuário Central + 4º Pilar / Núcleo Prateado + Epílogo & Créditos)**

---

### Fase 7 — Arte Final, Áudio, Polimento & Empacotamento (`≤ 32 MB`)

- [ ] **T7.1 — Arte Final (Atlases 32 cores + Fonte Bitmap PT-BR + Transições e Clima)**
- [ ] **T7.2 — Áudio Completo (8–10 Músicas `.xm/.ogg` + ~40 SFX + Crossfade)**
- [ ] **T7.3 — Balanceamento, QA Final e Release Linux/Windows (`≤ 32 MB`)**

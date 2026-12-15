# Decisões e Plano — A Academia da Fronteira

**Base:** GDD v1.0 (PDF extraído 14/12/2026) + código existente no repositório  
**Criado:** 14/12/2026  
**Status:** Revisão pós-implementação da base técnica (Milestone 1-2 quase concluído)

---

## 1. Estado atual do projeto

O repositório já possui a base técnica completa e compilando:

| Módulo | Arquivos | Estado |
|--------|----------|--------|
| Core / Loop | `main.c`, `game.h/c`, `constants.h` | ✅ Implementado (fixed timestep, render target 320×180, câmera, máquina de estados) |
| Memória | `memory.h/c` | ✅ Implementado (arena permanente + frame + mapa) |
| Mapa | `map.h/c` | ✅ Implementado (tiles, colisão sliding, portais, triggers, pathfinding simples) |
| Entidades | `entity.h/c` | ✅ Implementado (pool fixo 256, player, NPC, inimigo, projétil, baú, drop) |
| Combate | `combat.h/c` | ✅ Implementado (3 classes, 4 skills cada, hitstop, shake, números de dano) |
| UI | `ui.h/c` | ✅ Implementado (dialog typewriter, HUD, menu 5 abas, inventário 32 slots) |
| Save | `save.h/c` | ✅ Implementado (binário, 3 slots, magic number, CRC32) |
| Áudio | `audio.h/c` | ✅ Implementado (music crossfade, SFX pool, placeholders em código) |
| Partículas | `particle.h/c` | ✅ Implementado (folhas, faíscas, poeira, cura, mana, level up, morte) |
| Utils | `utils.h/c` | ✅ Implementado (math, string pool, formatação, debug) |
| Build | `build.sh`, `build.bat`, `raylib/` | ✅ Funcionando (Linux, ~58 KB executável) |
| Docs | `README.md`, `IMPLEMENTATION_PLAN.md` | ✅ Existentes |

**Executável:** `build/academia_fronteira` (~58 KB, muito abaixo do teto de 32 MB)  
**Controles:** WASD/setas (movimento), Z/Enter/Espaço (interagir/atacar), X/ESC (cancelar), Q/E (abas), K/L/;/' (skills), F3 (debug)

---

## 2. Comparação com o GDD e recomendações anteriores

O que está **alinhado** com o GDD e minhas recomendações iniciais:

- ✅ C11 + raylib, zero dependências externas
- ✅ Resolução interna 320×180 com escala inteira e letterbox
- ✅ Pool fixo de entidades (256) em vez de alocação dinâmica durante gameplay
- ✅ Três classes sobre o mesmo motor de combate (não três jogos separados)
- ✅ Salvamento binário com magic number e versão
- ✅ Hitstop, screen shake, flash, números de dano (game feel do GDD)
- ✅ Horta de ervas, afinidade de NPCs, flags de história (estrutura de dados pronta)

O que **precisa de atenção** (pontos onde o código atual diverge do que considerei ideal):

| # | Problema identificado | Impacto | Recomendação |
|---|----------------------|---------|--------------|
| 1 | `GameState` serializa o pool de entidades inteiro (`Entity entities[256]`), tornando o save muito maior que 4 KB e acoplado à memória de execução | Save frágil, versão difícil de evoluir, risco de corrupção | Separar `PersistentSaveData` (apenas o que precisa persistir) de `GameState` (estado de execução). Salvar só posição segura, capítulo, classe, nível, XP, ouro, inventário, flags, afinidade, horta. Nunca salvar projéteis, partículas, inimigos temporários. |
| 2 | `SkillID` enum reutiliza IDs 0-3 para todas as classes (`SKILL_SWORDSMAN_1 = 0` e `SKILL_ARCHER_1 = 0` são iguais) | Colisão lógica se skills forem indexadas globalmente | Usar IDs globais únicos (0-11) ou indexar skills por `[classe][index_da_classe]`. |
| 3 | `DialogBox.lines[8]` são `char *` brutos | Ponteiros podem dangling se a string de origem sair de escopo | Manter todas as strings de diálogo no `StringPool` (já existente em utils.h) ou alocar na arena permanente. |
| 4 | `g_game.state` (STATE_TITLE, PLAYING, etc.) está dentro do struct serializável `GameState` | Estado de máquina de UI sendo persistido desnecessariamente | Remover `state` do `GameState`. O save deve conter apenas dados do jogador/mundo, não o estado da tela atual. |
| 5 | Fixed timestep roda a 60 Hz, mas render não interpola entre frames | Movimento pode parecer menos suave em monitores não-60Hz | Adicionar interpolação visual (alpha = accumulator / FIXED_DT) no `Game_Draw` para renderizar entre ticks de lógica. |
| 6 | Habilidades estão hardcoded em funções separadas (`Skill_Swordsman_CircularSlash`, etc.) | Difícil de balancear e adicionar novas skills sem tocar código | Migrar para configuração baseada em dados (`SkillConfig` já existe em combat.h, mas precisa ser preenchida e usada de forma genérica). |
| 7 | Artes ainda não existem (comentadas em `LoadAssets()`) | Jogo não exibe sprites ainda | Criar placeholders PNG 16×16 / 16×24 imediatamente para validar o pipeline visual. |
| 8 | Nenhum mapa real do Tiled importado | Conteúdo do jogo ainda não existe | Criar pipeline Tiled → binário e pelo menos um mapa jogável (Oakhaven reduzido). |
| 9 | Plano de 12 semanas é otimista para uma pessoa sozinha (arte + mapas + diálogos + código) | Risco de não entregar no prazo | Revisar para 16-20 semanas ou reduzir escopo inicial (vertical slice do Prólogo antes dos 5 capítulos). |

---

## 3. Decisões adotadas (para registrar no projeto)

D1. **Manter C11 + raylib estática** — já está implementado e funciona. Não mudar.

D2. **Manter arena allocator de 3 camadas** (permanente / frame / mapa) — adequado para o escopo. Não introduzir `malloc` durante gameplay.

D3. **Manter pool fixo de 256 entidades** — suficiente para o escopo do jogo. Não mudar para listas encadeadas.

D4. **Salvamento separado de `GameState`** — criar `SaveGame` struct leve, serializado explicitamente com magic + versão + CRC32. Não gravar struct bruta.

D5. **IDs globais de skill** — renumerar `SkillID` para 0-11 (únicos) ou indexar por classe. Não manter colisão de IDs.

D6. **Diálogos via StringPool** — usar `StringPool_Add` / `StringPool_Get` para evitar ponteiros dangling.

D7. **Interpolação de renderização** — adicionar alpha no draw loop para suavizar movimento.

D8. **Vertical slice do Prólogo primeiro** — antes de produzir todos os 5 capítulos, entregar o Prólogo completo (início ao fim) com as 3 classes, para validar escopo e medir tempo real de produção.

D9. **Arte placeholder primeiro, definitiva depois** — criar atlas placeholders (cores sólidas por tile/tipo) para validar o pipeline, depois substituir por arte pixel final.

D10. **Um mapa de teste no Tiled antes dos mapas definitivos** — validar o conversor Tiled → binário com um mapa pequeno de 30×30.

---

## 4. Plano revisado de implementação

O plano original de 12 semanas está mantido como referência, mas ajustei o foco imediato com base no código existente.

### Fase A — Validação técnica (semanas 1-2, parcialmente já feito)

O código da base já está pronto. Restam:

- [ ] Criar `docs/` (este documento)
- [ ] Criar assets placeholders (`assets/atlas_world.png`, `assets/atlas_chars.png`, `assets/font_pixel.png`)
- [ ] Ativar carregamento de texturas em `main.c` (descomentar `LoadTexture`)
- [ ] Criar mapa de teste 30×30 no Tiled e pipeline de export
- [ ] Validar movimento 8-dir, colisão sliding, câmera, portais entre 2 mapas
- [ ] Corrigir D4 (separar save de GameState), D5 (IDs de skill), D6 (dialog via StringPool), D7 (interpolação)

**Critério de conclusão:** executável roda, jogador anda por 2 mapas conectados, colisão sólida, câmera suave, F3 debug funcional.

### Fase B — Combate e classes (semanas 3-4)

- [ ] Pool de entidades já existe; conectar player ao combate
- [ ] Implementar ataques básicos por classe (melee / projétil / magia)
- [ ] Implementar 1 skill por classe inicialmente (não as 4 de uma vez)
- [ ] Inimigos: Slime e Lobo Corrompido
- [ ] Hitstop, shake, flash, números de dano (já existe em combat.h, conectar)
- [ ] Debug: troca de classe em tempo real

**Critério de conclusão:** cada classe consegue derrotar inimigos na mesma arena, com feedback visual distinto.

### Fase C — Sistemas de RPG (semanas 5-6)

- [ ] Diálogos funcionais (carregar de `dialogs.txt`, typewriter, escolhas)
- [ ] Inventário 32 slots com uso de itens (poção, chave)
- [ ] Save/load correto (struct leve, versão, CRC)
- [ ] Flags de história e afinidade básica
- [ ] Menu pausa (Continuar, Salvar, Carregar, Sair)

**Critério de conclusão:** salvar, sair, carregar e recuperar o estado exato.

### Fase D — Vertical slice do Prólogo (semanas 7-10)

- [ ] Oakhaven reduzido (1 mapa ou 2 interconectados)
- [ ] 2-3 NPCs com diálogo
- [ ] Tarefa cotidiana + evento de ataque ao Portão Norte
- [ ] Escolha de classe (3 relíquias)
- + Combate com composição controlada de inimigos
- [ ] Encerramento do Prólogo + transição para "Prólogo concluído"

**Critério de conclusão:** Prólogo jogável do início ao fim com qualquer classe, sem comandos de debug. **Gate de decisão:** medir tempo real gasto neste slice para reestimar os Capítulos 1-5.

### Fase E — Capítulos 1-5 e polimento (semanas 11+)

Somente após o vertical slice ser aprovado:

- [ ] Mapas definitivos no Tiled (Oakhaven + 5 áreas principais)
- [ ] Diálogos de toda a história
- [ ] Rotinas de vila, horta, afinidade completa
- [ ] Forja, equipamentos, mentores
- [ ] Habilidades restantes (níveis 2, 4, 7, 10)
- [ ] Chefes e quebra-cabeças por classe
- [ ] Áudio definitivo (músicas .xm/.ogg, SFX ~40)
- [ ] Partículas e game feel final
- [ ] Balanceamento e otimização (< 32 MB)

---

## 5. Próximos passos imediatos (checklist)

Estes são os itens concretos para começar agora, sem alterar o escopo dos 5 capítulos ainda:

1. **Criar pasta `docs/`** — este documento fica aqui. Decisões futuras também vão para `docs/`.
2. **Criar assets placeholders** — 3 PNGs simples para validar renderização.
3. **Descomentar carregamento de assets em `main.c`** — `LoadTexture` para atlas_world e atlas_chars.
4. **Criar mapa de teste no Tiled** — 30×30 tiles, exportar, validar conversor.
5. **Aplicar correções D4, D5, D6, D7** — separar save, corrigir IDs de skill, dialog via StringPool, interpolação de render.
6. **Rodar build e testar movimento** — verificar que nada quebrou após as correções.

---

## 6. Observação sobre o outro plano (`IMPLEMENTATION_PLAN.md`)

O arquivo `IMPLEMENTATION_PLAN.md` existente no raiz cobre bem o escopo de 12 semanas e a estrutura de arquivos. Este documento (`docs/DECISIONS_AND_PLAN.md`) **não substitui** ele; complementa com:

- Decisões técnicas tomadas após ver o código real
- Problemas identificados na implementação atual
- Ajuste de foco para validar o Prólogo antes da campanha completa
- Checklist de próximos passos imediatos

Recomendo manter ambos: `IMPLEMENTATION_PLAN.md` como cronograma de alto nível, e `docs/` para decisões detalhadas, ADRs (Architecture Decision Records) e notas de planejamento à medida que o projeto avança.

---

*Este documento deve ser revisado a cada marco concluído. Não fazer alterações no código apenas com base nele — validar primeiro com build e teste jogável.*
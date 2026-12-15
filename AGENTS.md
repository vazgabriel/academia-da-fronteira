# AGENTS.md — A Academia da Fronteira

Este arquivo define as regras obrigatórias para qualquer agente de IA (ou desenvolvedor humano) trabalhando neste repositório. **Leia este arquivo por completo antes de editar qualquer código.**

---

## 1. Identidade do Projeto e Restrições Inegociáveis

**A Academia da Fronteira** é um RPG 2D Top-Down linear (Prólogo + 5 Capítulos) em **C++17 Minimalista + raylib** (Zero Engine).

| Restrição | Regra Inegociável |
|---|---|
| **Linguagem** | **C++17 Minimalista** (`-std=c++17 -fno-exceptions -fno-rtti`). Sem engines, sem dependências externas além de `raylib` + STL básica + libc/libm. |
| **Estilo C++** | **"C com superpoderes" (Data-Oriented):** structs planos, funções em namespaces, `std::array`, `std::vector` (fora do loop de gameplay), `std::string` / `std::string_view`, `enum class`, `constexpr`, operadores em `Vector2`. **PROIBIDO:** herança de classes, `virtual`, `std::shared_ptr`, templates complexos, exceções, RTTI e `<iostream>`. |
| **Compilação** | Zero warnings sob `-Wall -Wextra -Wpedantic -Wshadow -Werror`. Build de debug e testes **sempre** com `-fsanitize=address,undefined`. |
| **Linkagem** | **Estática** contra `raylib/lib/libraylib.a` (nunca depender de `libraylib.so` em runtime). |
| **Orçamento em Disco** | Executável + todos os assets ≤ **32 MB** (alvo ideal: 8–16 MB). |
| **Resolução Interna** | **320×180 px** (16:9) com `RenderTexture2D`, `TEXTURE_FILTER_POINT` e **escala inteira** + letterbox. Nunca usar MSAA. |
| **Memória** | Pools fixos (`std::array`) + `std::vector` pré-alocado no carregamento de mapa/assets. **Zero alocações dinâmicas durante o loop de gameplay.** |
| **Regra de Ouro do GDD** | As 3 classes (Espadachim, Arqueiro, Mago) compartilham o **mesmo motor de regras, estados e mapas** — nunca crie código de jogo paralelo por classe. |

---

## 2. Documentos de Referência (Fonte Única de Verdade)

> **Atenção:** `IMPLEMENTATION_PLAN.md` e `docs/DECISIONS_AND_PLAN.md` são artefatos históricos da fase inicial em C e estão **obsoletos**. A fonte única de verdade são os documentos abaixo:

1. [`docs/MASTER_PLAN.md`](docs/MASTER_PLAN.md) — Plano mestre consolidado, fases e lista de tarefas atômicas (`T0.1`..`T7.3`) com critérios de conclusão.
2. [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — Arquitetura C++17 Minimalista, separação Simulação (`AF_HEADLESS`) vs. Render, structs canônicos, save binário versionado e pipeline de build/testes.
3. [`docs/CODING_RULES.md`](docs/CODING_RULES.md) — Padrões de C++17 Minimalista, catálogo de bugs proibidos e limites de tamanho de arquivo.
4. [`docs/CONTENT_SPEC.md`](docs/CONTENT_SPEC.md) — Formatos exatos de mapas (`.afmap`), diálogos (`dialogs.txt`), atlases PNG, fonte bitmap, elenco, flags e errata oficial do GDD.
5. [`docs/PROGRESS.md`](docs/PROGRESS.md) — Rastreador vivo de tarefas e log de handoff entre sessões.

---

## 3. Fluxo Obrigatório de Trabalho (Por Sessão)

Nunca tente implementar uma fase inteira de uma vez. Trabalhe **estritamente uma tarefa atômica (`Tx.y`) por vez**:

1. **Ler contexto mínimo:** Leia `docs/PROGRESS.md` e a tarefa exata em `docs/MASTER_PLAN.md`. Leia apenas os arquivos `.hpp`/`.cpp` relevantes para essa tarefa.
2. **Confirmar escopo:** Se a tarefa exigir alterar structs em `types.hpp` ou formato de save/mapa, consulte `docs/ARCHITECTURE.md` e `docs/CONTENT_SPEC.md` antes de codar.
3. **Implementar de forma mínima e limpa:**
   - Respeite o limite de **máximo ~450 linhas por arquivo `.cpp`** (se passar, divida por responsabilidade).
   - Não deixe funções stub fingindo funcionar (`// TODO` escondido atrás de números mágicos ou variáveis não usadas).
   - Se algo não pertence à tarefa atual, **não implemente** — anote em `docs/PROGRESS.md`.
4. **Escrever / atualizar testes automatizados:**
   - Toda lógica de simulação (colisão, movimento, combate, XP/level, inventário, flags, diálogo, save/load, horta, parser de mapa) **deve ter teste unitário headless** em `tests/` (compilado com `-DAF_HEADLESS`, roda sem janela gráfica).
5. **Executar o Gate de Verificação (OBRIGATÓRIO):**
   - Execute `./scripts/check.sh` (testes headless com ASan/UBSan + `-Werror`, build debug, build release estático, verificação `ldd` sem `libraylib.so`, verificação de tamanho ≤ 32 MB e validadores de assets).
   - **Nunca declare uma tarefa concluída sem colar a saída real de sucesso do `./scripts/check.sh`.**
6. **Atualizar `docs/PROGRESS.md`:**
   - Marque a tarefa concluída, liste os arquivos modificados, registre o resultado do `./scripts/check.sh` e indique qual é a próxima tarefa.

---

## 4. Protocolo de Escalação ("Bate e Volta" com o Agente Revisor)

Este projeto usa um fluxo colaborativo: você executa as tarefas atômicas do dia a dia, e o usuário pode levar decisões maiores, revisões de fase ou geração de assets para um **agente revisor mais forte**.

**PARE e avise o usuário (pedindo para consultar o agente revisor)** sempre que ocorrer qualquer um destes casos:
1. **Fim de Fase / Gate importante:** Ao concluir a **Fase 1**, **Fase 2**, **Fase 3** e especialmente o **Gate do Prólogo (Fase 4)** — peça revisão de arquitetura e qualidade antes de avançar.
2. **Mudança arquitetural ou de contrato:** Se você achar necessário alterar o formato binário de `SaveData`, o formato `.afmap`, o grafo de dependências em `docs/ARCHITECTURE.md` ou criar um novo subsistema fora do plano.
3. **Requisito ambíguo no GDD:** Se algo não estiver resolvido em `docs/CONTENT_SPEC.md`, não invente mecânicas — proponha 2 opções curtas para o usuário validar com o revisor.
4. **Bug persistente ou falha de sanitizer (ASan/UBSan):** Se você tentar corrigir um bug/crash/warning **duas vezes** e ele persistir, pare! Nunca desabilite warnings, sanitizers ou remova testes — entregue um resumo curto (erro exato + arquivos + o que tentou) para o usuário mandar ao revisor.
5. **Geração de arte, sprites, ícones ou áudio:** Use placeholders determinísticos via `tools/gen_placeholders.py` para não bloquear o código, e avise o usuário quando um conjunto de sprites/atlases estiver pronto para ser encomendado ao agente revisor/gerador de imagens.

Ao escalar para o usuário, forneça sempre um bloco curto **"Resumo para o Revisor"** com: (a) tarefa atual (`Tx.y`), (b) dúvida/problema exato, (c) arquivos envolvidos e (d) opções ou erro completo.

---

## 5. Regras de Ouro Anti-Bugs (Obrigatórias)

Cada uma destas regras evita bugs reais que já aconteceram na versão inicial deste repositório:

- **Fonte única de tipos:** Todo valor numérico constante vive em `src/config.hpp`; todo `enum class` e struct de dados vive em `src/types.hpp`. Nunca duplique definições.
- **Sem herança nem over-engineering:** Sem `virtual`, sem hierarquias de classes, sem `shared_ptr`, sem `<iostream>`. Prefira structs planos + funções livres em namespaces (`Map::`, `Combat::`, `Save::`).
- **Timers separados:** Nunca reutilize um único `state_timer` para invulnerabilidade, flash, stun, ataque e dash. Cada efeito tem seu próprio campo `float` dedicado em `Entity`.
- **Acumuladores em float:** Nunca some `static_cast<int>(dt * taxa)` em inteiros (`(int)(0.0166f * 2.0f) == 0` para sempre!). Use acumulador `float` (`mp_regen_accum`).
- **Velocidade vs. Knockback:** Nunca sobrescreva impulso de knockback na rotina de input ou no estado `AIState::Stunned`. Separe `move_vel` de `knockback_vel` (com decaimento suave).
- **Input com Fixed Timestep:** Nunca chame `IsKeyPressed()` dentro do loop `while (accumulator >= FIXED_DT)`. Capture `InputState` **uma vez por frame de tela** antes do loop e limpe os flags `*_pressed` após o primeiro tick.
- **Save separado do estado de execução:** Nunca serialize `SimState` bruto nem o pool de entidades em disco. Serialize apenas `SaveData` (`static_assert(sizeof(SaveData) < 4096)` + magic + versão + CRC32 + escrita atômica `.tmp` → rename).
- **Validação de limites:** Use `std::array` / `std::vector` com validação explícita antes de indexar (especialmente enums com valor `None = -1`).
- **Ordem de desenho:** `LAYER_GROUND` → `LAYER_OBJECTS` → Entidades (ordenadas por `pos.y` via `std::sort`) → `LAYER_OVERHEAD` → Partículas → Números de dano → UI.
- **Limpeza ao trocar de mapa:** `Game::LoadMap` limpa entidades efêmeras do mapa anterior (mantendo o jogador) antes de spawnar as novas.
- **Sem código morto "decorativo":** Não grave números mágicos (`hit_count = -3`, `enemy_type = 99`) fingindo que uma mecânica existe sem handler real e sem teste.

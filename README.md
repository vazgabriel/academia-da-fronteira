# A Academia da Fronteira

RPG 2D Top-Down Linear (Prólogo + 5 Capítulos) em **C++17 Minimalista + raylib** (Zero Engine).

## Visão Geral

| Aspecto | Detalhe |
|---|---|
| **Gênero** | RPG 2D Top-Down (Ação / Tático) |
| **Tecnologia** | C++17 Minimalista (`-fno-exceptions -fno-rtti`) + raylib estática |
| **Resolução** | 320×180 px (escala inteira 16:9 + letterbox) |
| **Orçamento** | ≤ 32 MB em disco (alvo: 8–16 MB) |
| **Estrutura** | Prólogo + 5 Capítulos lineares |
| **Classes** | Espadachim, Arqueiro, Mago (escolha permanente no Prólogo) |
| **Hub** | Guarnição de Oakhaven (~14 NPCs nomeados + Horta de Ervas) |

## Build e Verificação

```bash
# Gate completo (testes headless ASan/UBSan + build debug + build release estático + ldd + tamanho)
./scripts/check.sh

# Rodar o jogo (release estático)
./build/academia_fronteira

# Ou apenas compilar debug/release
./build.sh debug
./build.sh release
```

## Controles Atuais

| Tecla | Ação |
|---|---|
| `WASD` / Setas | Movimento 8 direções / Navegação de menus |
| `J` / `Z` | Ataque básico / Confirmar |
| `E` / `Enter` / `Espaço` | Interagir (NPCs, baús) / Confirmar |
| `K` / `L` | Habilidades ativas equipadas (slots 1 e 2) |
| `X` / `ESC` | Menu de pausa / Voltar |
| `Q` / `E` | Trocar abas no menu de pausa |
| `F3` | Debug overlay (FPS, hitboxes, portais, troca de classe `1`–`4`) |

## Documentação (Fonte Única de Verdade)

- [`AGENTS.md`](AGENTS.md) — Regras obrigatórias de engenharia e protocolo de revisão.
- [`docs/MASTER_PLAN.md`](docs/MASTER_PLAN.md) — Plano mestre e tarefas atômicas (`T0.1`..`T7.3`).
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — Arquitetura C++17 Minimalista e separação Simulação vs. Render.
- [`docs/CODING_RULES.md`](docs/CODING_RULES.md) — Padrões de código e anti-patterns proibidos.
- [`docs/CONTENT_SPEC.md`](docs/CONTENT_SPEC.md) — Formatos de mapas `.afmap`, `dialogs.txt`, atlases e errata do GDD.
- [`docs/PROGRESS.md`](docs/PROGRESS.md) — Progresso vivo e handoff entre sessões.

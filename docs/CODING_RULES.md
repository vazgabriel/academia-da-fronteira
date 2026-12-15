# Regras de Engenharia em C++17 Minimalista — A Academia da Fronteira

Este guia define os padrões de código e os erros proibidos. **Verifique antes de encerrar qualquer tarefa.**

---

## 1. Disciplina de Compilação e Estilo

- **Padrão:** `g++ -std=c++17 -fno-exceptions -fno-rtti`.
- **Flags obrigatórias em todo build:** `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- **Debug e Testes:** Sempre compilar com `-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer`.
- **Tamanho máximo por arquivo `.cpp`:** Alvo de **150 a 450 linhas**. Passou de ~500 linhas? Divida por responsabilidade.
- **Zero warnings silenciados:** Nunca adicione `-Wno-*` no `build.sh`.
- **C++17 Minimalista:**
  - ✅ **USE:** `struct` plano com valores padrão nos membros, `namespace`, `enum class`, `constexpr`, `std::array`, `std::vector` (fora do loop de gameplay), `std::string` / `std::string_view`, `std::sort`, `static_assert`, operadores de `Vector2` (`src/vec2.hpp`), `<cstdio>` (`std::snprintf` / `std::printf`).
  - ❌ **PROIBIDO:** herança de classes, `virtual`, `std::shared_ptr`, templates complexos, `try/catch/throw`, `dynamic_cast`, `<iostream>` (infla o binário e lentifica compilação), `using namespace std;` em headers.
- **Nomenclatura:**
  - Namespaces / Funções públicas: `Modulo::VerboSubstantivo` (ex.: `Combat::ApplyHit`, `Save::WriteSlot`).
  - Tipos e `enum class`: `PascalCase` (`SaveData`, `EntityType`, `PlayerClass::Swordsman`).
  - Variáveis e membros: `snake_case` (`invuln_timer`, `current_map_id`).
  - Constantes `constexpr`: `UPPER_SNAKE_CASE` (`GAME_WIDTH`, `MAX_ENTITIES`).

---

## 2. Catálogo de Anti-Patterns Proibidos

### ❌ Regra 1 — Nunca duplique constantes ou tipos entre headers
Todo `constexpr` global vive em `src/config.hpp`; todo `enum class` e struct compartilhado vive em `src/types.hpp`.

### ❌ Regra 2 — Nunca acumule taxas fracionárias convertendo `dt` para `int`
```cpp
// ❌ ERRADO: a 60 Hz, dt * 2.0f == 0.033f -> vira 0 para sempre!
player.mp += static_cast<int>(dt * 2.0f);

// ✅ CERTO: acumulador float:
player.mp_regen_accum += dt * MP_REGEN_PER_SEC;
while (player.mp_regen_accum >= 1.0f) {
    player.mp_regen_accum -= 1.0f;
    if (player.mp < player.max_mp) player.mp++;
}
```

### ❌ Regra 3 — Nunca sobrecarregue um único `state_timer` para vários efeitos
Use campos dedicados (`invuln_timer`, `flash_timer`, `stun_timer`, `attack_timer`, `dash_timer`, `buff_timer`).

### ❌ Regra 4 — Nunca sobrescreva knockback na rotina de input ou `AIState::Stunned`
```cpp
// ✅ CERTO: move_vel + knockback_vel separados, com decaimento suave:
Vector2 total_vel = ent.move_vel + ent.knockback_vel;
float decay = std::max(0.0f, 1.0f - KNOCKBACK_DECAY * dt);
ent.knockback_vel *= decay;
```

### ❌ Regra 5 — Nunca chame `IsKeyPressed()` dentro do loop `while (accumulator >= FIXED_DT)`
Capture `InputState` **uma vez por frame de tela** em `main.cpp` e limpe `Input::ClearEdgeTriggers(input)` após o primeiro tick.

### ❌ Regra 6 — Sempre valide limites antes de indexar (especialmente enums com `None = -1`)
```cpp
// ❌ ERRADO: se id == MusicID::None (-1), acessa memória fora do array!
// ✅ CERTO:
int idx = static_cast<int>(id);
if (idx < 0 || idx >= static_cast<int>(MusicID::Count)) return;
```

### ❌ Regra 7 — Nunca modifique `start_color` in-place ao interpolar partículas
Guarde `start_color` e `end_color` na `Particle` e calcule a cor interpolada via `Utils::ColorLerp(p.start_color, p.end_color, t)`.

### ❌ Regra 8 — Zero alocações dinâmicas no loop de gameplay
- Entidades (`std::array<Entity, MAX_ENTITIES>`), partículas (`std::array<Particle, MAX_PARTICLES>`) e números de dano (`std::array<DamageNumber, MAX_DAMAGE_NUMBERS>`) vivem em arrays fixos.
- `std::vector` só é redimensionado no carregamento de mapa/diálogo/init — nunca dê `push_back` sem `reserve` a cada frame.

### ❌ Regra 9 — Nunca esconda features não implementadas atrás de valores mágicos
Nada de `hit_count = -3` ou `enemy_type = 99` sem handler real e sem teste unitário. Use `enum class ProjEffect` explícito e só adicione o caso quando implementar de verdade.

### ❌ Regra 10 — Nunca use gravidade de plataforma em RPG Top-Down
Drops usam `z_height` e `z_vel` (altura visual sobre o chão) em vez de acelerar `pos.y` para o sul.

### ❌ Regra 11 — Nunca serialize `SimState` bruto no disco
Use `Save::Pack` / `Save::Unpack` para um `SaveData` POD versionado (`static_assert(sizeof(SaveData) < 4096)`), com CRC32 e gravação atômica (`.tmp` → `rename`).

---

## 3. Padrão de Testes Headless (`tests/test_main.cpp`)

Todo módulo da camada de simulação deve ter testes cobrindo:
1. **Caso feliz** (fluxo principal).
2. **Casos de borda** (HP = 0, inventário cheio, `max == 0`, índices negativos/fora do limite, arquivo corrompido).
3. **Regressões** (todo bug corrigido ganha um teste para nunca mais voltar).

---

## 4. Checklist Pré-Entrega de Toda Tarefa

- [ ] `./scripts/check.sh` executado e 100% verde (testes headless ASan/UBSan + debug + release estático + `ldd` sem `libraylib.so` + tamanho ≤ 32 MB).
- [ ] Nenhum arquivo `.cpp` ultrapassou ~500 linhas sem justificativa.
- [ ] Novos comportamentos de simulação possuem testes em `tests/`.
- [ ] Nenhum `virtual`, herança, `shared_ptr`, exceção ou `<iostream>` foi introduzido.
- [ ] `docs/PROGRESS.md` atualizado com resultado do gate e próxima tarefa.

# Especificação de Conteúdo, Assets e Formatos — A Academia da Fronteira

Este documento define os contratos exatos entre **código (C)**, **ferramentas de build (Python)** e **arte/narrativa (PNG, mapas, diálogos, áudio)**.

---

## 1. Errata Oficial do GDD v1.0 (Decisões Canônicas)

Durante a auditoria do GDD v1.0, foram identificados pequenos pontos que precisam de definição canônica para evitar inconsistências:

1. **Inconsistência dos Pilares nos Capítulos 3 e 4:**
   - O GDD lista 4 Pilares de Contenção em 5 Capítulos, mas cita "Terceiro Pilar" tanto no Capítulo 3 quanto no Capítulo 4.
   - **Resolução Canônica:**
     - **Cap. 1 (*Sussurros na Trilha*):** Trilha do Musgo & **1º Pilar** (rachado por dentro).
     - **Cap. 2 (*As Águas Turvas*):** Pântano de Salgueiro & **2º Pilar** (Guardião Anfíbio).
     - **Cap. 3 (*Ecos Subterrâneos*):** Minas de Ferro-Velho & **3º Pilar** (revelação do autômato de defesa).
     - **Cap. 4 (*O Cerco de Cinzas*):** Defesa de Oakhaven sitiada ao lado do mentor escolhido + travessia do **Bosque Alto** (copa das árvores antigas) para abrir o **Selo de Acesso ao Santuário** (não repete o 3º Pilar).
     - **Cap. 5 (*O Coração do Bosque*):** Santuário Central & **4º Pilar** (Núcleo Prateado / confronto final).
2. **Atalhos de Habilidades Ativas:**
   - Conforme GDD Seção 5: o jogador desbloqueia 4 habilidades (níveis 2, 4, 7, 10) e equipa **até 2 habilidades** em atalhos rápidos (`K` e `L`), podendo trocar quais 2 estão equipadas na aba `Skills` do menu de pausa.
3. **Resolução e Tipografia em 320×180:**
   - Como a tela inteira tem apenas `320×180 px`, fontes grandes (14–20 px) quebram o layout.
   - **Padrão de UI:** Fonte pixel principal de **6×8 px** (ou **8×8 px** no máximo) com suporte a acentuação PT-BR (`áàâãéêíóôõúçÁÀÂÃÉÊÍÓÔÕÚÇ`). Títulos podem usar escala inteira `2×` (`12×16 px`).

---

## 2. Especificação Visual e Atlases (Orçamento: ~1–2 MB total)

### 2.1 Paleta de Cores
- Paleta unificada de **32 cores** (estilo GBA acolhedor: verdes quentes para Oakhaven/floresta, tons terrosos para madeira/pedra, violáceo/ciano para a névoa corrompida e magia arcana).
- Todos os PNGs finais salvos em **PNG indexado (ou RGBA otimizado)** sem antialiasing e com fundo transparente (`alpha = 0`).

### 2.2 `assets/atlas/atlas_world.png` (Tiles 16×16 px)
- **Grade:** 16 colunas × N linhas (largura fixa `256 px`, altura múltipla de `16 px`, ex.: `256×256` = 256 tiles).
- **Tile ID `0`** = vazio (não desenhar). IDs `1..255` mapeiam para:
  - `col = (tile_id - 1) % 16`, `row = (tile_id - 1) / 16`.
- **Faixas reservadas de IDs:**
  - `1..48`: Terreno base (grama, variações, caminhos de terra/pedra, água animada, pântano, piso de mina, piso de ruína).
  - `49..96`: Estruturas de Oakhaven (paredes de madeira/pedra, telhados, portas, janelas, cercas, canteiros da horta em 4 estágios, forja, estantes).
  - `97..144`: Natureza e biomas (troncos e copas de árvores em `LAYER_OVERHEAD`, arbustos, flores, pontes, rochas, cristais, pilares de contenção).
  - `145..192`: Objetos interativos de classe e dungeon (rocha rachada, bloco empurrável, alavanca/alvo, braseiro apagado/aceso, obelisco rúnico, baú fechado/aberto, relíquias).
  - `193..255`: Decoração, sombras e efeitos de cenário.

### 2.3 `assets/atlas/atlas_chars.png` (Personagens e Inimigos)
- **Célula padrão de personagem:** `16×24 px` (ancorado nos pés: `x` centralizado em `8`, `y` na base `24`).
- **Layout por personagem (1 linha = 1 personagem/classe, 16 colunas = 256 px de largura):**
  - Colunas `0..3`: Andando **Baixo** (`DIR_DOWN`, frame 0 = idle).
  - Colunas `4..7`: Andando **Cima** (`DIR_UP`).
  - Colunas `8..11`: Andando **Esquerda** (`DIR_LEFT`).
  - Colunas `12..15`: Andando **Direita** (`DIR_RIGHT`).
- **Linhas reservadas:**
  - Linhas `0..3`: Jogador (`0`: Aprendiz, `1`: Espadachim, `2`: Arqueiro, `3`: Mago).
  - Linhas `4..17`: 14 NPCs nomeados de Oakhaven (`4`: Vane, `5`: Lyra, `6`: Alaric, `7`: Bruna, `8`: Tomás, `9..17`: moradores).
  - Linhas `18..25`: Inimigos (`18`: Slime, `19`: Lobo Corrompido, `20`: Morcego, `21`: Esqueleto, `22`: Golem, `23`: Guardião Anfíbio, `24`: Autômato, `25`: Núcleo Prateado).
- *(Nota: chefes maiores `32×32` podem usar um arquivo separado `assets/atlas/atlas_bosses.png` na Fase 6/7 sem complicar a grade `16×24`.)*

---

## 3. Formato de Mapas (`data/maps/*.json` → `assets/maps/*.afmap`)

O jogo **nunca** faz parse de JSON ou TMX em C durante gameplay. O script `tools/build_maps.py` compila mapas fonte para binário compacto `.afmap` (little-endian).

### 3.1 Cabeçalho Binário `.afmap` (v1)
```c
typedef struct {
    uint32_t magic;         // 0x504D4641 ("AFMP")
    uint16_t version;       // 1
    uint16_t map_id;        // 0..MAX_MAPS-1
    uint16_t width;         // em tiles (ex: 30..64)
    uint16_t height;        // em tiles (ex: 20..64)
    uint8_t  music_id;      // MusicID padrão do mapa
    uint8_t  portal_count;  // <= MAX_PORTALS_PER_MAP (16)
    uint8_t  trigger_count; // <= MAX_TRIGGERS_PER_MAP (32)
    uint8_t  spawn_count;   // <= MAX_SPAWNS_PER_MAP (32)
    char     name[32];      // UTF-8 null-terminated
} AfMapHeader;
```
Seguido sequencialmente por:
1. `uint16_t tiles[3][width * height]` (Ground, Objects, Overhead).
2. `uint8_t collision[width * height]` (bitfield `TILE_SOLID`, `TILE_WATER`, `TILE_NO_WALK`, etc.).
3. `AfMapPortal portals[portal_count]` (`x, y, w, h, target_map_id, target_x, target_y, req_flag`).
4. `AfMapTrigger triggers[trigger_count]` (`x, y, w, h, trigger_id, trigger_type, param`).
5. `AfMapSpawn spawns[spawn_count]` (`x, y, entity_type, subtype_id, min_chapter, max_chapter, flag_id`).

### 3.2 Validações Obrigatórias de `tools/build_maps.py`
- Todo `target_map_id` de portal existe no índice de mapas.
- Todo `(target_x, target_y)` de portal cai dentro do mapa destino e em tile **não sólido**.
- Nenhum spawn cai em tile sólido ou fora dos limites.
- Contagens respeitam os limites `MAX_*_PER_MAP`.

---

## 4. Formato de Diálogos (`assets/dialogs.txt`)

Arquivo único UTF-8, organizado por chave textual legível e validado por `tools/validate_dialogs.py`.

### 4.1 Sintaxe
```text
# Comentários começam com #
# Formato:
# [CHAVE]
# speaker: <npc_id ou -1 para narrador>
# text: Linha 1 do texto (word-wrap automático em C, máx 180 chars por página)
# page: Segunda página do mesmo diálogo (opcional)
# choice: <texto da opção> -> <acao:param> (opcional, máx 4 escolhas)

[VANE_PROLOGUE_01]
speaker: 0
text: Recruta! Hoje é o Dia da Prova em Oakhaven.
page: Ajude Bruna na forja, Lyra no portão norte e Mestre Alaric na biblioteca antes do anoitecer.

[RELIC_SWORD_CHOOSE]
speaker: -1
text: A Lâmina da Guarda pulsa com firmeza. Deseja seguir o caminho do Espadachim?
choice: Empunhar a Lâmina (Espadachim) -> CHOOSE_CLASS:1
choice: Voltar -> CLOSE:0
```

### 4.2 Limites de Tela (320×180)
- Caixa de diálogo: `x=4, y=120, w=312, h=56` (área útil interna com margem `8px`: `296×36 px`).
- Com fonte `6×8 px` (`+2px` entrelinha = `10px/linha`): cabem **~46 caracteres por linha × 3 linhas** por página (~135 caracteres seguros por página).
- `tools/validate_dialogs.py` deve **falhar** se alguma `text:`/`page:` exceder 3 linhas após word-wrap ou se houver chaves duplicadas / ações desconhecidas.

---

## 5. Faixas Reservadas de `story_flags[512]`

Para evitar colisões de IDs entre capítulos e sessões diferentes, toda flag deve ser registrada em `src/flag_ids.h` seguindo estas faixas:

| Faixa | Uso |
|---|---|
| `0..49` | **Prólogo** (tarefas de Bruna/Lyra/Alaric, ataque ao portão, escolha de classe, fim do prólogo) |
| `50..99` | **Capítulo 1** (patrulha desaparecida, 1º Pilar, atalhos/puzzles) |
| `100..149` | **Capítulo 2** (pontes do pântano, Guardião Anfíbio, 2º Pilar) |
| `150..199` | **Capítulo 3** (minas, quebra-cabeças de classe, 3º Pilar, revelação do autômato) |
| `200..249` | **Capítulo 4** (cerco de Oakhaven, defesa com mentor, selo do Bosque Alto) |
| `250..299` | **Capítulo 5** (Santuário Central, 4º Pilar / Núcleo Prateado, epílogo) |
| `300..399` | **Oakhaven / Side / Afinidade** (itens perdidos entregues, eventos de 1–3 estrelas, descontos) |
| `400..479` | **Interações Ambientais Persistentes** (rochas quebradas, alavancas acionadas, braseiros acesos, obeliscos lidos) |
| `480..511` | **Reservado / Sistema** |

---

## 6. Elenco dos 14 Moradores de Oakhaven (`npc_id: 0..13`)

| ID | Nome | Papel | Área Principal |
|---|---|---|---|
| `0` | Comandante Vane | Líder / Mentor Espadachim | Pátio da Academia |
| `1` | Caçadora Lyra | Batedora / Mentora Arqueira | Portão Norte |
| `2` | Mestre Alaric | Erudito / Mentor Mago | Boticário & Biblioteca |
| `3` | Ferreira Bruna | Melhoria de armas/armaduras | Forja & Oficina |
| `4` | Carpinteiro Tomás | Flechas, reparos e utilitários | Forja & Oficina |
| `5` | Dona Marta | Cozinheira / Cuidados da Horta | Horta Comunitária |
| `6` | Guarda Henrique | Sentinela do Portão | Portão Norte |
| `7` | Guarda Clara | Sentinela de Patrulha | Pátio da Academia |
| `8` | Jovem Leo | Aprendiz curioso (dá dicas) | Pátio da Academia |
| `9` | Velho Breno | Historiador aposentado | Biblioteca / Praça |
| `10` | Mercadora Sofia | Itens básicos e sementes | Praça Central |
| `11` | Herbalista Helena | Dicas de sementes e poções | Horta / Boticário |
| `12` | Lenhador Caio | Relatos da borda do bosque | Portão Norte |
| `13` | Menina Nina | Perde itens / eventos leves | Praça / Pátio |

---

## 7. Orçamento de Áudio e Disco (Meta Final: 8–16 MB, Teto: 32 MB)

| Categoria | Meta | Teto Máximo |
|---|---|---|
| Binário estático (`-O2 -flto -s`) | ~2.0 MB | 3.5 MB |
| Atlases PNG (32 cores) + Fonte | ~1.0 MB | 2.5 MB |
| Mapas `.afmap` (~15) + `dialogs.txt` | ~0.3 MB | 0.8 MB |
| Músicas (8–10 `.xm`/`.mod` ou `.ogg` mono 22kHz) | ~3.0 MB | 8.0 MB |
| SFX (~40 `.wav` 16-bit mono ou `.ogg`) | ~1.2 MB | 3.0 MB |
| **Total Empacotado** | **~7.5 MB** | **≤ 32.0 MB** |

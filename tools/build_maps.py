#!/usr/bin/env python3
"""Compila mapas fonte em JSON (.json) para binario .afmap (formato v1).

Uso:
  python3 tools/build_maps.py          # Gera assets/maps/*.afmap a partir de data/maps/*.json
  python3 tools/build_maps.py --check  # Apenas valida (nao grava arquivos)

Formato de saida .afmap (little-endian, conforme docs/CONTENT_SPEC.md Sec. 3.1):
  Cabeçalho:
    uint32_t magic         = 0x504D4641 ("AFMP")
    uint16_t version       = 1
    uint16_t map_id        = 0..MAX_MAPS-1
    uint16_t width         = em tiles
    uint16_t height        = em tiles
    uint8_t  music_id      = MusicID padrao do mapa
    uint8_t  portal_count  = <= MAX_PORTALS_PER_MAP (16)
    uint8_t  trigger_count = <= MAX_TRIGGERS_PER_MAP (32)
    uint8_t  spawn_count   = <= MAX_SPAWNS_PER_MAP (32)
    char     name[32]      = UTF-8 null-terminated
  Seguido por:
    1. uint16_t tiles[3][width * height] (Ground, Objects, Overhead)
    2. uint8_t collision[width * height] (bitfield TILE_*)
    3. AfMapPortal portals[portal_count]  (x, y, w, h, target_map_id, target_x, target_y, req_flag)
    4. AfMapTrigger triggers[trigger_count] (x, y, w, h, trigger_id, trigger_type, param)
    5. AfMapSpawn spawns[spawn_count]     (x, y, entity_type, subtype_id, min_chapter, max_chapter, flag_id)
"""

import json
import os
import struct
import sys

# Limites (sincronizados com src/config.hpp)
MAX_MAPS = 20
MAX_PORTALS_PER_MAP = 16
MAX_TRIGGERS_PER_MAP = 32
MAX_SPAWNS_PER_MAP = 32

AFMAP_MAGIC = 0x504D4641  # "AFMP" little-endian
AFMAP_VERSION = 1

ENTITY_TYPE_MAP = {
    "None": 0,
    "Player": 1,
    "NPC": 2,
    "Enemy": 3,
    "Projectile": 4,
    "Chest": 5,
    "ItemDrop": 6,
}

DATA_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "maps")
ASSETS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "maps")


def pack_header(map_id, width, height, music_id, portal_count, trigger_count, spawn_count, name):
    name_bytes = name.encode("utf-8")[:31]
    name_field = name_bytes + b"\x00" * (32 - len(name_bytes))
    return struct.pack("<IHHHHBBBB32s",
                       AFMAP_MAGIC,
                       AFMAP_VERSION,
                       map_id,
                       width,
                       height,
                       music_id,
                       portal_count,
                       trigger_count,
                       spawn_count,
                       name_field)


def pack_portal(portal):
    return struct.pack("<ffffiffi",
                       portal["x"], portal["y"], portal["w"], portal["h"],
                       portal["target_map_id"],
                       portal["target_x"],
                       portal["target_y"],
                       portal.get("req_flag", -1))


def pack_trigger(trigger):
    return struct.pack("<ffffiii",
                       trigger["x"], trigger["y"], trigger["w"], trigger["h"],
                       trigger["trigger_id"],
                       trigger.get("trigger_type", 0),
                       trigger.get("param", 0))


def pack_spawn(spawn):
    return struct.pack("<ffiiiiii",
                       spawn["x"], spawn["y"],
                       ENTITY_TYPE_MAP[spawn["type"]],
                       spawn["subtype_id"],
                       spawn.get("dialogue_id", 0),
                       spawn.get("min_chapter", 0),
                       spawn.get("max_chapter", 5),
                       spawn.get("flag_id", -1))


def validate_map(m, maps_by_id, check_only=False):
    errors = []
    wid = m.get("width", 0)
    hgt = m.get("height", 0)
    mid = m.get("map_id", -1)

    # Limites de dimensao
    if wid <= 0 or hgt <= 0:
        errors.append(f"mapa {mid}: dimensoes invalidas {wid}x{hgt}")
        return errors

    # tiles: 3 camadas de width*height
    tiles = m.get("tiles", [])
    if len(tiles) != 3:
        errors.append(f"mapa {mid}: esperado 3 camadas de tiles, encontrou {len(tiles)}")
    for li, layer in enumerate(tiles):
        if len(layer) != hgt:
            errors.append(f"mapa {mid}: camada {li} tem {len(layer)} linhas, esperado {hgt}")
        else:
            for y, row in enumerate(layer):
                if len(row) != wid:
                    errors.append(f"mapa {mid}: camada {li}, linha {y} tem {len(row)} colunas, esperado {wid}")

    # collision: width * height
    collision = m.get("collision", [])
    if len(collision) != hgt:
        errors.append(f"mapa {mid}: collision tem {len(collision)} linhas, esperado {hgt}")
    else:
        for y, row in enumerate(collision):
            if len(row) != wid:
                errors.append(f"mapa {mid}: collision linha {y} tem {len(row)} colunas, esperado {wid}")

    # map_id valido
    if mid < 0 or mid >= MAX_MAPS:
        errors.append(f"mapa {mid}: map_id fora do intervalo [0, {MAX_MAPS-1}]")

    # Contagens
    portals = m.get("portals", [])
    triggers = m.get("triggers", [])
    spawns = m.get("spawns", [])
    if len(portals) > MAX_PORTALS_PER_MAP:
        errors.append(f"mapa {mid}: {len(portals)} portais > limite {MAX_PORTALS_PER_MAP}")
    if len(triggers) > MAX_TRIGGERS_PER_MAP:
        errors.append(f"mapa {mid}: {len(triggers)} triggers > limite {MAX_TRIGGERS_PER_MAP}")
    if len(spawns) > MAX_SPAWNS_PER_MAP:
        errors.append(f"mapa {mid}: {len(spawns)} spawns > limite {MAX_SPAWNS_PER_MAP}")

    # Validar portais (destino existe e eh nao-solido no MAPA DESTINO)
    for i, p in enumerate(portals):
        target_map_id = p.get("target_map_id", -1)
        if target_map_id not in maps_by_id:
            errors.append(f"mapa {mid}: portal {i} target_map_id {target_map_id} nao existe")
            continue
        target_map = maps_by_id[target_map_id]
        t_w = target_map.get("width", 0)
        t_h = target_map.get("height", 0)
        t_collision = target_map.get("collision", [])
        tx = p.get("target_x", 0)
        ty = p.get("target_y", 0)
        # Converter pixels para tiles no mapa destino
        tx_tile = int(tx // 16)
        ty_tile = int(ty // 16)
        if not (0 <= tx_tile < t_w and 0 <= ty_tile < t_h):
            errors.append(f"mapa {mid}: portal {i} destino ({tx},{ty}) fora dos limites do mapa {target_map_id}")
        elif t_collision and 0 <= ty_tile < len(t_collision) and 0 <= tx_tile < len(t_collision[0]):
            if t_collision[ty_tile][tx_tile] & 1:  # TILE_SOLID
                errors.append(f"mapa {mid}: portal {i} destino ({tx_tile},{ty_tile}) eh solido no mapa {target_map_id}")

    # Validar spawns (nao em tile solido, dentro dos limites)
    for i, s in enumerate(spawns):
        sx = s.get("x", 0) / 16.0
        sy = s.get("y", 0) / 16.0
        if collision and 0 <= sy < hgt and 0 <= sx < wid:
            if collision[int(sy)][int(sx)] & 1:
                errors.append(f"mapa {mid}: spawn {i} em tile solido ({int(sx)},{int(sy)})")

    return errors


def compile_map(path, check_only=False):
    with open(path, "r", encoding="utf-8") as f:
        m = json.load(f)

    mid = m.get("map_id", -1)
    name = m.get("name", f"mapa_{mid}")
    wid = m.get("width", 0)
    hgt = m.get("height", 0)
    music_id = m.get("music_id", 0)

    tiles = m.get("tiles", [])
    collision = m.get("collision", [])
    portals = m.get("portals", [])
    triggers = m.get("triggers", [])
    spawns = m.get("spawns", [])

    # Montar binario
    buf = bytearray()
    buf.extend(pack_header(mid, wid, hgt, music_id,
                           len(portals), len(triggers), len(spawns), name))

    # Tiles: 3 camadas
    for layer in tiles:
        for y in range(hgt):
            for x in range(wid):
                buf.extend(struct.pack("<H", layer[y][x] if y < len(layer) and x < len(layer[y]) else 0))

    # Collision
    for y in range(hgt):
        for x in range(wid):
            buf.extend(struct.pack("<B", collision[y][x] if y < len(collision) and x < len(collision[y]) else 0))

    # Portais
    for p in portals:
        buf.extend(pack_portal(p))

    # Triggers
    for t in triggers:
        buf.extend(pack_trigger(t))

    # Spawns
    for s in spawns:
        buf.extend(pack_spawn(s))

    if not check_only:
        os.makedirs(ASSETS_DIR, exist_ok=True)
        out_path = os.path.join(ASSETS_DIR, f"map_{mid:02d}.afmap")
        with open(out_path, "wb") as f:
            f.write(bytes(buf))
        print(f"  OK: {os.path.basename(path)} -> {out_path} ({len(buf)} bytes)")

    return buf


def main() -> int:
    check_only = "--check" in sys.argv

    if not os.path.isdir(DATA_DIR):
        if check_only:
            print("OK: data/maps nao existe, nada para validar.")
            return 0
        print(f"ERRO: {DATA_DIR} nao encontrado.")
        return 1

    # Primeiro passo: carregar todos os JSON para validar referencias cruzadas
    maps = []
    json_files = sorted([f for f in os.listdir(DATA_DIR) if f.endswith(".json")])
    maps_by_id = {}
    id_counts = {}
    for fname in json_files:
        path = os.path.join(DATA_DIR, fname)
        with open(path, "r", encoding="utf-8") as f:
            m = json.load(f)
        m["_source"] = fname
        maps.append(m)
        mid = m.get("map_id", -1)
        maps_by_id[mid] = m
        id_counts[mid] = id_counts.get(mid, 0) + 1

    # Validar duplicados de verdade antes do loop
    for mid, count in id_counts.items():
        if count > 1:
            print(f"ERRO: map_id {mid} aparece {count} vezes (duplicado)")

    if check_only:
        print("=== Modo --check: validando mapas ===")

    errors = []
    for m in maps:
        mid = m.get("map_id", -1)
        fname = m["_source"]
        map_errors = validate_map(m, maps_by_id, check_only=check_only)
        for e in map_errors:
            errors.append(f"[{fname}] {e}")

    if errors:
        print("VALIDACAO FALHOU:")
        for e in errors:
            print(f"  - {e}")
        return 1

    if not check_only:
        print("=== Compilando mapas ===")
        for m in maps:
            path = os.path.join(DATA_DIR, m["_source"])
            compile_map(path, check_only=False)
        print("Todos os mapas compilados com sucesso.")
    else:
        print("OK: todos os mapas validos.")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

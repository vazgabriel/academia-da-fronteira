#!/usr/bin/env python3
"""Gerador de atlases PNG placeholder (apenas stdlib Python).

Gera:
  assets/atlas/atlas_world.png  -- 256x256, tiles 16x16 (256 tiles)
  assets/atlas/atlas_chars.png  -- 256x624, personagens 16x24 em 4 dirs x 4 frames (26 linhas)

Sem dependencias externas: usa apenas zlib/struct do stdlib para escrever PNG.
"""

import os
import struct
import zlib

ATLAS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "atlas")
TILE_SIZE = 16
CHAR_W = 16
CHAR_H = 24
CHARS_PER_ROW = 16  # 4 dirs x 4 frames
CHAR_ROWS = 26      # 4 player + 14 NPCs + 8 enemies
WORLD_SIZE = 256    # 16 col x 16 row de tiles 16x16


# ---------------------------------------------------------------------------
# Encoder PNG minimo (stdlib apenas)
# ---------------------------------------------------------------------------

def _png_chunk(chunk_type: bytes, data: bytes) -> bytes:
    """Monta um chunk PNG: comprimento(4) + tipo(4) + dados + CRC32(4)."""
    length = struct.pack(">I", len(data))
    crc = zlib.crc32(chunk_type + data) & 0xFFFFFFFF
    return length + chunk_type + data + struct.pack(">I", crc)


def _png_signature() -> bytes:
    return b"\x89PNG\r\n\x1a\n"


def _ihdr(width: int, height: int) -> bytes:
    data = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)  # RGBA, sem interlace
    return _png_chunk(b"IHDR", data)


def _idat(raw_scanlines: bytes) -> bytes:
    compressed = zlib.compress(raw_scanlines, level=9)
    return _png_chunk(b"IDAT", compressed)


def _iend() -> bytes:
    return _png_chunk(b"IEND", b"")


def write_png(path: str, width: int, height: int, rgba_pixels: list) -> None:
    """Escreve um arquivo PNG RGBA simples (filtro 0 = None em cada scanline)."""
    scanlines = bytearray()
    row_bytes = width * 4
    for y in range(height):
        scanlines.append(0)  # filtro: Nenhum
        scanlines.extend(rgba_pixels[y * row_bytes:(y + 1) * row_bytes])

    png = bytearray()
    png.extend(_png_signature())
    png.extend(_ihdr(width, height))
    png.extend(_idat(bytes(scanlines)))
    png.extend(_iend())

    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(bytes(png))


# ---------------------------------------------------------------------------
# Cor a partir de um indice de tile (placeholder deterministico)
# ---------------------------------------------------------------------------

def tile_color(tile_id: int) -> tuple:
    """Retorna (R,G,B,A) para um tile_id. Tile 0 = vazio (transparente)."""
    if tile_id == 0:
        return (0, 0, 0, 0)
    # Cores distintas por faixa (CONTENT_SPEC Sec. 2.2)
    base_hues = {
        (1, 48):     (90, 180, 90),     # terreno: verde
        (49, 96):    (160, 120, 80),    # estruturas: marrom
        (97, 144):   (60, 100, 60),     # natureza: verde escuro
        (145, 192):  (200, 120, 40),    # interativos: laranja
        (193, 255):  (120, 80, 160),    # decoracao: roxo
    }
    r, g, b = 128, 128, 128
    for (lo, hi), (cr, cg, cb) in base_hues.items():
        if lo <= tile_id <= hi:
            r, g, b = cr, cg, cb
            break
    # Variacao sutil pelo id para diferenciar tiles dentro da faixa
    r = min(255, r + (tile_id * 7) % 40 - 20)
    g = min(255, g + (tile_id * 13) % 40 - 20)
    b = min(255, b + (tile_id * 19) % 40 - 20)
    return (r, g, b, 255)


def char_color(row: int) -> tuple:
    """Cor base por linha de personagem (placeholder)."""
    palette = [
        (220, 220, 100, 255),  # 0 Aprendiz (amarelo)
        (200, 60, 60, 255),    # 1 Espadachim (vermelho)
        (60, 160, 80, 255),    # 2 Arqueiro (verde)
        (80, 120, 220, 255),   # 3 Mago (azul)
        (210, 140, 60, 255),   # 4 Vane
        (180, 90, 160, 255),   # 5 Lyra
        (120, 180, 120, 255),  # 6 Alaric
        (200, 100, 100, 255),  # 7 Bruna
        (160, 140, 100, 255),  # 8 Tomas
        (140, 180, 200, 255),  # 9 Marta
        (100, 160, 140, 255),  # 10 Henrique
        (180, 140, 100, 255),  # 11 Clara
        (200, 180, 100, 255),  # 12 Leo
        (140, 120, 100, 255),  # 13 Breno
        (160, 160, 160, 255),  # 14 Sofia
        (180, 100, 180, 255),  # 15 Helena
        (120, 160, 200, 255),  # 16 Caio
        (200, 160, 120, 255),  # 17 Nina
        (120, 60, 60, 255),    # 18 Slime
        (100, 40, 120, 255),   # 19 Lobo
        (100, 100, 40, 255),   # 20 Morcego
        (140, 100, 100, 255),  # 21 Esqueleto
        (100, 100, 120, 255),  # 22 Golem
        (60, 140, 140, 255),   # 23 Guardiao Anfibio
        (120, 80, 80, 255),    # 24 Automato
        (180, 180, 60, 255),   # 25 Nucleo Prateado
    ]
    if 0 <= row < len(palette):
        return palette[row]
    return (128, 128, 128, 255)


# ---------------------------------------------------------------------------
# Geracao dos atlases
# ---------------------------------------------------------------------------

def gen_world_atlas() -> bytearray:
    """Gera pixels RGBA do atlas de mundo (256x256, tiles 16x16)."""
    w = WORLD_SIZE
    h = WORLD_SIZE
    pixels = bytearray(w * h * 4)
    # Fundo transparente
    for i in range(0, len(pixels), 4):
        pixels[i] = 0
        pixels[i + 1] = 0
        pixels[i + 2] = 0
        pixels[i + 3] = 0

    tiles_per_row = w // TILE_SIZE  # 16
    for tile_id in range(1, 256):  # 0 = vazio
        col = (tile_id - 1) % tiles_per_row
        row = (tile_id - 1) // tiles_per_row
        if row >= tiles_per_row:
            break
        r, g, b, a = tile_color(tile_id)
        tx0 = col * TILE_SIZE
        ty0 = row * TILE_SIZE
        for ty in range(TILE_SIZE):
            for tx in range(TILE_SIZE):
                px = ((ty0 + ty) * w + (tx0 + tx)) * 4
                pixels[px] = r
                pixels[px + 1] = g
                pixels[px + 2] = b
                pixels[px + 3] = a

        # Borda interna sutil para diferenciar tiles adjacentes
        edge_r = min(255, r + 30)
        edge_g = min(255, g + 30)
        edge_b = min(255, b + 30)
        for ty in range(TILE_SIZE):
            pixels[((ty0 + ty) * w + tx0) * 4 + 0] = edge_r
            pixels[((ty0 + ty) * w + tx0) * 4 + 1] = edge_g
            pixels[((ty0 + ty) * w + tx0) * 4 + 2] = edge_b
            pixels[((ty0 + ty) * w + tx0 + TILE_SIZE - 1) * 4 + 0] = edge_r
            pixels[((ty0 + ty) * w + tx0 + TILE_SIZE - 1) * 4 + 1] = edge_g
            pixels[((ty0 + ty) * w + tx0 + TILE_SIZE - 1) * 4 + 2] = edge_b
        for tx in range(TILE_SIZE):
            pixels[(ty0 * w + tx0 + tx) * 4 + 0] = edge_r
            pixels[(ty0 * w + tx0 + tx) * 4 + 1] = edge_g
            pixels[(ty0 * w + tx0 + tx) * 4 + 2] = edge_b
            pixels[((ty0 + TILE_SIZE - 1) * w + tx0 + tx) * 4 + 0] = edge_r
            pixels[((ty0 + TILE_SIZE - 1) * w + tx0 + tx) * 4 + 1] = edge_g
            pixels[((ty0 + TILE_SIZE - 1) * w + tx0 + tx) * 4 + 2] = edge_b

    return pixels


def gen_chars_atlas() -> bytearray:
    """Gera pixels RGBA do atlas de personagens (256x624, 16x24 celulas)."""
    w = CHAR_W * CHARS_PER_ROW  # 256
    h = CHAR_H * CHAR_ROWS      # 624
    pixels = bytearray(w * h * 4)
    for i in range(0, len(pixels), 4):
        pixels[i] = 0
        pixels[i + 1] = 0
        pixels[i + 2] = 0
        pixels[i + 3] = 0

    # Direcoes: Down=0, Up=1, Left=2, Right=3
    dir_offset_x = [0, 4, 8, 12]

    for row in range(CHAR_ROWS):
        r, g, b, a = char_color(row)
        for d in range(4):  # 4 direcoes
            for f in range(4):  # 4 frames
                col = dir_offset_x[d] + f
                tx0 = col * CHAR_W
                ty0 = row * CHAR_H

                # Corpo do personagem (retangulo preenchido)
                body_w = CHAR_W - 4
                body_h = CHAR_H - 4
                bx0 = tx0 + 2
                by0 = ty0 + 2
                for ty in range(body_h):
                    for tx in range(body_w):
                        px = ((by0 + ty) * w + (bx0 + tx)) * 4
                        pixels[px] = r
                        pixels[px + 1] = g
                        pixels[px + 2] = b
                        pixels[px + 3] = a

                # Linha indicadora de direcao (no centro superior do corpo)
                cx = tx0 + CHAR_W // 2
                cy = ty0 + CHAR_H // 2
                line_len = 6
                dx, dy = {
                    0: (0, 1),   # Down: aponta para baixo
                    1: (0, -1),  # Up: aponta para cima
                    2: (-1, 0),  # Left
                    3: (1, 0),   # Right
                }[d]
                for i in range(line_len):
                    lx = cx + dx * i
                    ly = cy + dy * i
                    if 0 <= lx < w and 0 <= ly < h:
                        px = (ly * w + lx) * 4
                        pixels[px] = 255
                        pixels[px + 1] = 255
                        pixels[px + 2] = 255
                        pixels[px + 3] = 255

    return pixels


def main() -> int:
    world_path = os.path.join(ATLAS_DIR, "atlas_world.png")
    chars_path = os.path.join(ATLAS_DIR, "atlas_chars.png")

    write_png(world_path, WORLD_SIZE, WORLD_SIZE, gen_world_atlas())
    print(f"Gerado: {world_path} ({WORLD_SIZE}x{WORLD_SIZE})")

    write_png(chars_path, CHAR_W * CHARS_PER_ROW, CHAR_H * CHAR_ROWS, gen_chars_atlas())
    print(f"Gerado: {chars_path} ({CHAR_W * CHARS_PER_ROW}x{CHAR_H * CHAR_ROWS})")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

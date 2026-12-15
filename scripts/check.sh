#!/bin/bash
# Gate obrigatorio de verificacao — A Academia da Fronteira
# Roda: validadores Python (se existirem) + testes headless (ASan/UBSan) +
#       build debug + build release estatico + checagem ldd + orcamento <= 32 MB.

set -euo pipefail

BUILD_DIR="build"
mkdir -p "${BUILD_DIR}"

echo "========================================"
echo "1. Validadores de conteudo (tools/)"
echo "========================================"
if [ -f "tools/build_maps.py" ]; then
    python3 tools/build_maps.py --check
fi
if [ -f "tools/validate_dialogs.py" ]; then
    python3 tools/validate_dialogs.py
fi
echo "OK (validadores)"

echo "========================================"
echo "2. Testes Headless (ASan + UBSan + -Werror)"
echo "========================================"
SIM_SRCS="src/assets.cpp src/utils.cpp src/data_tables.cpp src/map.cpp src/particle.cpp src/audio.cpp src/combat.cpp src/entity.cpp src/save.cpp src/game.cpp src/ui.cpp"
g++ -std=c++17 -fno-exceptions -fno-rtti -g -O1 \
    -Wall -Wextra -Wpedantic -Wshadow -Werror \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DAF_HEADLESS -Isrc -Iraylib/include \
    tests/test_main.cpp ${SIM_SRCS} -o "${BUILD_DIR}/run_tests" -lm
"${BUILD_DIR}/run_tests"

echo "========================================"
echo "3. Build Debug do Jogo (ASan + UBSan)"
echo "========================================"
./build.sh debug

echo "========================================"
echo "4. Build Release Estatico"
echo "========================================"
./build.sh release

echo "========================================"
echo "5. Verificacao de Linkagem Estatica (ldd)"
echo "========================================"
if ldd "${BUILD_DIR}/academia_fronteira" | grep -iq raylib; then
    echo "ERRO: Binario depende dinamicamente de libraylib!"
    ldd "${BUILD_DIR}/academia_fronteira"
    exit 1
fi
echo "OK: Sem dependencia dinamica de libraylib."

echo "========================================"
echo "6. Orcamento em Disco (<= 32 MB)"
echo "========================================"
BIN_BYTES=$(stat -c%s "${BUILD_DIR}/academia_fronteira")
ASSETS_BYTES=$(du -sb assets | cut -f1)
TOTAL_BYTES=$((BIN_BYTES + ASSETS_BYTES))
MAX_BYTES=$((32 * 1024 * 1024))
TOTAL_KB=$((TOTAL_BYTES / 1024))
echo "Binario: ${BIN_BYTES} bytes | Assets: ${ASSETS_BYTES} bytes | Total: ${TOTAL_KB} KB (teto: 32768 KB)"
if [ "${TOTAL_BYTES}" -gt "${MAX_BYTES}" ]; then
    echo "ERRO: Orcamento de 32 MB excedido!"
    exit 1
fi

echo "========================================"
echo "GATE VERDE: Todas as verificacoes passaram!"
echo "========================================"

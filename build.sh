#!/bin/bash
# Build script para A Academia da Fronteira (C++17 Minimalista + raylib estatica)
# Uso: ./build.sh [release|debug]

set -euo pipefail

MODE="${1:-release}"
PROJECT_NAME="academia_fronteira"
SRC_DIR="src"
BUILD_DIR="build"
RAYLIB_INC="raylib/include"
RAYLIB_LIB_A="raylib/lib/libraylib.a"

if [ ! -f "${RAYLIB_LIB_A}" ]; then
    echo "ERRO: ${RAYLIB_LIB_A} nao encontrado! Linkagem estatica obrigatoria."
    exit 1
fi

mkdir -p "${BUILD_DIR}"

COMMON_FLAGS="-std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow -Werror -I${SRC_DIR} -I${RAYLIB_INC} -D_DEFAULT_SOURCE"
LIBS="-Lraylib/lib -lGL -lm -lpthread -ldl -lrt"

if [ "${MODE}" = "debug" ]; then
    OUT="${BUILD_DIR}/${PROJECT_NAME}_debug"
    CXXFLAGS="${COMMON_FLAGS} -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer"
    echo "=== Compilando ${PROJECT_NAME} (DEBUG + ASan/UBSan) ==="
    g++ ${CXXFLAGS} ${SRC_DIR}/*.cpp "${RAYLIB_LIB_A}" -o "${OUT}" ${LIBS}
    echo "Build debug concluido: ${OUT}"
elif [ "${MODE}" = "release" ]; then
    OUT="${BUILD_DIR}/${PROJECT_NAME}"
    CXXFLAGS="${COMMON_FLAGS} -O2 -flto -s"
    echo "=== Compilando ${PROJECT_NAME} (RELEASE ESTATICO) ==="
    g++ ${CXXFLAGS} ${SRC_DIR}/*.cpp "${RAYLIB_LIB_A}" -o "${OUT}" ${LIBS}
    strip "${OUT}"
    SIZE=$(stat -c%s "${OUT}")
    echo "Build release concluido: ${OUT} (${SIZE} bytes)"
    cp -r assets "${BUILD_DIR}/" 2>/dev/null || true
else
    echo "Uso: $0 [release|debug]"
    exit 1
fi

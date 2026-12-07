#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CPP_DIR="$ROOT_DIR/cpp"
BUILD_DIR="$CPP_DIR/build-wasm"
OUT_DIR="$ROOT_DIR/frontend/public/wasm"

if ! command -v emcc >/dev/null 2>&1; then
  echo "Error: Emscripten (emcc) not found in PATH. Source emsdk_env.sh first." >&2
  exit 1
fi

mkdir -p "$OUT_DIR"

if command -v cmake >/dev/null 2>&1; then
  mkdir -p "$BUILD_DIR"
  emcmake cmake -S "$CPP_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
  cmake --build "$BUILD_DIR"
else
  em++ -std=c++17 -O2 -I"$CPP_DIR/include" \
    "$CPP_DIR/src/Position.cpp" \
    "$CPP_DIR/src/Move.cpp" \
    "$CPP_DIR/src/Board.cpp" \
    "$CPP_DIR/src/MoveGenerator.cpp" \
    "$CPP_DIR/src/GameState.cpp" \
    "$CPP_DIR/src/bindings.cpp" \
    --bind \
    -sWASM=1 \
    -sMODULARIZE=1 \
    -sEXPORT_NAME=createChessModule \
    -sALLOW_MEMORY_GROWTH=1 \
    -sENVIRONMENT=web \
    -o "$OUT_DIR/chess_core.js"
fi

echo "WebAssembly build complete: $OUT_DIR/chess_core.js & $OUT_DIR/chess_core.wasm"

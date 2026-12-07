# ChessMind — C++17 & WebAssembly Chess Application

A two-player local ("pass-and-play") chess web application where **all chess rules, move generation, validation, and game state management are written from scratch in C++17** and compiled to **WebAssembly** via Emscripten, paired with a clean **React + Vite** presentation layer.

> **Important Scope Note**: This project intentionally contains **no chess engine, AI opponent, or search algorithm** (no Minimax, Negamax, Alpha-Beta, etc.). The C++ core is architected so a custom search engine can be added later without rewriting the board or move generator.

---

## 1. Architecture Overview (Three Independent Layers)

1. **C++ Chess Core (`cpp/include/`, `cpp/src/`)**
   - Zero dependency on React, DOM, or Emscripten (except `bindings.cpp`).
   - Owns board state, piece representation, pseudo-legal & legal move generation, special rules (castling, en passant, promotion), check/checkmate/stalemate detection, threefold repetition, insufficient material, fifty-move rule, SAN generation, Zobrist hashing, and O(1) `makeMove` / `unmakeMove`.
2. **WebAssembly Integration (`cpp/src/bindings.cpp`, `frontend/src/services/`)**
   - `bindings.cpp` uses **Emscripten Embind** to expose `ChessGame` (`reset`, `getSnapshot`, `getLegalMovesFrom`, `tryMove`, `undoMove`, `claimDraw`, `acceptDraw`, `resign`, `perft`, `loadFEN`, `getFEN`).
   - `wasmLoader.js` dynamically loads the modularized ES6 WebAssembly module from `frontend/public/wasm/chess_core.js`.
   - `chessEngine.js` wraps `ChessGame` cleanly for React.
3. **React Frontend (`frontend/src/`)**
   - Pure presentation and user interaction layer: renders the 8×8 board, SVG pieces, drag-and-drop / click-to-move interactions, legal move dots/rings, last-move & check highlights, move history (SAN), captured pieces, promotion dialog, draw claims, resignation/draw confirmation modals, and game result modal.
   - **Never validates chess rules independently**—every move attempt and diagnostic message comes directly from C++.

---

## 2. Project Structure

```text
chessmind/
├── cpp/
│   ├── CMakeLists.txt
│   ├── include/
│   │   ├── Board.h
│   │   ├── GameState.h
│   │   ├── Move.h
│   │   ├── MoveGenerator.h
│   │   ├── Piece.h
│   │   └── Position.h
│   └── src/
│       ├── Board.cpp
│       ├── GameState.cpp
│       ├── Move.cpp
│       ├── MoveGenerator.cpp
│       ├── Position.cpp
│       └── bindings.cpp
├── frontend/
│   ├── index.html
│   ├── package.json
│   ├── vite.config.js
│   ├── public/wasm/            # Output folder for compiled chess_core.js & chess_core.wasm
│   └── src/
│       ├── App.jsx
│       ├── main.jsx
│       ├── components/
│       │   ├── CapturedPieces.jsx
│       │   ├── ChessBoard.jsx
│       │   ├── ConfirmModal.jsx
│       │   ├── GameStatus.jsx
│       │   ├── MoveHistory.jsx
│       │   ├── PieceIcon.jsx
│       │   ├── PromotionDialog.jsx
│       │   └── ResultModal.jsx
│       ├── services/
│       │   ├── chessEngine.js
│       │   └── wasmLoader.js
│       └── styles/
│           ├── App.css
│           └── Board.css
├── scripts/
│   ├── build_wasm.ps1
│   └── build_wasm.sh
├── tests/
│   ├── GameStateTests.cpp
│   ├── MoveGenerationTests.cpp
│   ├── SpecialMovesTests.cpp
│   └── TestFramework.h
├── Makefile
└── README.md
```

---

## 3. Setup & Build Instructions

### Step A: Install Emscripten SDK (emsdk)

**Windows (PowerShell):**
```powershell
git clone https://github.com/emscripten-core/emsdk.git C:\emsdk
cd C:\emsdk
.\emsdk install latest
.\emsdk activate latest
.\emsdk_env.ps1
```

**macOS / Linux:**
```bash
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
```

Verify installation:
```bash
emcc --version
```

### Step B: Compile the C++ Chess Core to WebAssembly

From the project root (`d:\chessmind`), with `emsdk_env` active in your terminal:

**Windows (PowerShell):**
```powershell
.\scripts\build_wasm.ps1
```

**macOS / Linux:**
```bash
chmod +x scripts/build_wasm.sh
./scripts/build_wasm.sh
```

This runs CMake with `emcmake` (or falls back to `em++` directly if CMake is not installed) and outputs:
- `frontend/public/wasm/chess_core.js`
- `frontend/public/wasm/chess_core.wasm`

### Step C: Install Frontend Dependencies & Run Vite

```bash
cd frontend
npm install
npm run dev
```

Open the printed local URL (default `http://localhost:5173`) in your browser.

---

## 4. Running C++ Unit Tests & Perft

You can run the native C++ test suite (which includes **Perft** verification up to depth 4, special moves, illegal move diagnostics, threefold repetition, 50-move rule, insufficient material, SAN disambiguation, and undo) using `g++` or `CMake`:

**Using `g++` directly (Windows PowerShell / Linux / macOS):**
```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Icpp/include -Itests \
  cpp/src/Position.cpp cpp/src/Move.cpp cpp/src/Board.cpp \
  cpp/src/MoveGenerator.cpp cpp/src/GameState.cpp \
  tests/MoveGenerationTests.cpp tests/SpecialMovesTests.cpp tests/GameStateTests.cpp \
  -o chess_tests
./chess_tests
```

**Using CMake:**
```bash
cmake -S cpp -B cpp/build-native
cmake --build cpp/build-native
ctest --test-dir cpp/build-native --output-on-failure
```

### Verified Perft Results (Starting Position)

| Depth | Expected Nodes | Verified |
|---:|---:|---|
| 1 | 20 | Passed |
| 2 | 400 | Passed |
| 3 | 8,902 | Passed |
| 4 | 197,281 | Passed |

Additional Perft positions verified: Kiwipete (depths 1–3), En Passant / Rook Pin Position 3 (depths 1–4), and Promotion / Castling Position 5 (depths 1–3).

---

## 5. How the C++ Chess Core Works

1. **Board Representation (`Board`)**: Uses a compact 64-element `std::array<Piece, 64>` mailbox (`0 = a1` to `63 = h8`), tracked king square indices (`kingSquares_[2]`), castling bitmask (`KQkq`), en passant target square, halfmove/fullmove counters, and an incremental 64-bit **Zobrist hash**.
2. **Zero-Copy `makeMove` / `unmakeMove`**: Each move populates an `UndoInfo` snapshot (captured piece, prior castling rights, prior en passant square, clocks, and Zobrist hash) so moves can be tested and reversed in O(1) without copying the board.
3. **Legal Move Generation (`MoveGenerator`)**: Generates pseudo-legal moves per piece type, checks castling path emptiness and square-attack safety, and filters out any move that leaves the mover's king in check using `makeMove` → `isInCheck` → `unmakeMove`.
4. **Rule & Diagnostic Engine (`GameState`)**:
   - Returns structured `MoveResult` diagnostics (`WrongTurn`, `KingInCheck`, `PieceCannotMoveThere`, `MissingPromotion`, `GameAlreadyOver`).
   - Computes Standard Algebraic Notation (`buildSAN`) with proper file/rank disambiguation and `+` / `#` suffixes.
   - Detects checkmate, stalemate, insufficient material (including same-colored bishop endgames), threefold/fivefold repetition (using FIDE-accurate `computeRepetitionKey()` that accounts for legal en passant availability), and the 50/75-move rule with explicit draw-claim support.

---

## 6. Future Chess Engine Integration Guide

The C++ core was designed for direct reuse by a future search engine:

1. **Create `cpp/include/Engine.h` and `cpp/src/Engine.cpp`** without modifying `Board` or `MoveGenerator`:
   - **Evaluation (`evaluate(const Board&)`)**: Combine material counts (`board.countPieces`), piece-square tables, king safety, and pawn structure.
   - **Search (`negamax` / `alphaBeta` / `quiescence`)**: Reuse `MoveGenerator::generateLegalMoves`, `MoveGenerator::generateLegalCaptures` (already implemented), and `Board::makeMove` / `Board::unmakeMove`.
   - **Transposition Table**: Index directly using `board.getZobristHash()` (already maintained incrementally on every move).
   - **Move Ordering & Iterative Deepening**: Score captures (MVV-LVA), promotions, and killer/TT moves before searching deeper plies (8–10 plies).
2. **Expose via `bindings.cpp`**: Add a `suggestBestMove(int depth)` or `searchTimeMs(int ms)` method on `ChessWasmBridge` (optionally running in a **Web Worker** so the browser UI stays responsive during deep searches).
3. **Connect to React**: Add an optional "Hint" or "Play vs Engine" button in `App.jsx` that calls `chessEngine.suggestBestMove()`.

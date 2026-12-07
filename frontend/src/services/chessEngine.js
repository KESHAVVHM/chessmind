import { loadChessWasmModule } from './wasmLoader';

/**
 * Thin JavaScript service wrapping the C++ `ChessGame` Embind class.
 * All chess rules, move generation, validation, and game state live strictly in C++.
 */
export class ChessEngineService {
  constructor() {
    this.module = null;
    this.game = null;
  }

  async init() {
    if (this.game) return;
    this.module = await loadChessWasmModule();
    this.game = new this.module.ChessGame();
  }

  destroy() {
    if (this.game) {
      this.game.delete();
      this.game = null;
    }
  }

  ensureReady() {
    if (!this.game) {
      throw new Error('Chess WebAssembly module is not initialized yet.');
    }
  }

  getSnapshot() {
    this.ensureReady();
    return this.game.getSnapshot();
  }

  getLegalMovesFrom(square) {
    this.ensureReady();
    return this.game.getLegalMovesFrom(square);
  }

  tryMove(fromSquare, toSquare, promotion = '') {
    this.ensureReady();
    return this.game.tryMove(fromSquare, toSquare, promotion);
  }

  undoMove() {
    this.ensureReady();
    return this.game.undoMove();
  }

  reset() {
    this.ensureReady();
    this.game.reset();
  }

  claimDraw() {
    this.ensureReady();
    return this.game.claimDraw();
  }

  acceptDraw() {
    this.ensureReady();
    return this.game.acceptDraw();
  }

  resign(side) {
    this.ensureReady();
    return this.game.resign(side);
  }

  getFEN() {
    this.ensureReady();
    return this.game.getFEN();
  }

  loadFEN(fen) {
    this.ensureReady();
    return this.game.loadFEN(fen);
  }
}

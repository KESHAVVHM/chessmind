import React, { useEffect, useMemo, useRef, useState } from 'react';
import { ChessEngineService } from './services/chessEngine';
import ChessBoard from './components/ChessBoard';
import GameStatus from './components/GameStatus';
import MoveHistory from './components/MoveHistory';
import CapturedPieces from './components/CapturedPieces';
import PromotionDialog from './components/PromotionDialog';
import ResultModal from './components/ResultModal';
import ConfirmModal from './components/ConfirmModal';

export default function App() {
  const engineRef = useRef(null);

  const [wasmReady, setWasmReady] = useState(false);
  const [wasmError, setWasmError] = useState('');
  const [snapshot, setSnapshot] = useState(null);

  const [selectedSquare, setSelectedSquare] = useState(null);
  const [legalMoves, setLegalMoves] = useState([]);
  const [flipped, setFlipped] = useState(false);
  const [feedbackMessage, setFeedbackMessage] = useState('');

  const [pendingPromotion, setPendingPromotion] = useState(null);
  const [showResultModal, setShowResultModal] = useState(false);
  const [confirmAction, setConfirmAction] = useState(null); // 'resign' | 'draw' | null

  useEffect(() => {
    let active = true;
    const service = new ChessEngineService();
    engineRef.current = service;

    service
      .init()
      .then(() => {
        if (!active) {
          service.destroy();
          return;
        }
        setSnapshot(service.getSnapshot());
        setWasmReady(true);
      })
      .catch((err) => {
        if (active) {
          setWasmError(err?.message || 'Failed to initialize C++ WebAssembly module.');
        }
      });

    return () => {
      active = false;
      service.destroy();
      engineRef.current = null;
    };
  }, []);

  const legalTargets = useMemo(() => {
    const map = new Map();
    for (const m of legalMoves) {
      if (!map.has(m.to)) {
        map.set(m.to, { isCapture: m.isCapture, isPromotion: m.isPromotion });
      }
    }
    return map;
  }, [legalMoves]);

  const syncSnapshot = () => {
    if (!engineRef.current) return;
    const next = engineRef.current.getSnapshot();
    setSnapshot(next);
    if (next.isGameOver) {
      setShowResultModal(true);
    }
  };

  const clearSelection = () => {
    setSelectedSquare(null);
    setLegalMoves([]);
  };

  const selectSquare = (sq) => {
    if (!engineRef.current || !snapshot || snapshot.isGameOver) return;
    const piece = snapshot.board[sq];
    if (!piece) {
      clearSelection();
      return;
    }
    if (piece[0] !== snapshot.turn) {
      clearSelection();
      setFeedbackMessage(
        `Wrong turn: it is ${snapshot.turn === 'w' ? "White's" : "Black's"} turn to move.`
      );
      return;
    }
    setFeedbackMessage('');
    setSelectedSquare(sq);
    setLegalMoves(engineRef.current.getLegalMovesFrom(sq));
  };

  const attemptMove = (fromSq, toSq, promotion = '') => {
    if (!engineRef.current || !snapshot) return;
    const result = engineRef.current.tryMove(fromSq, toSq, promotion);

    if (result.needsPromotion) {
      setPendingPromotion({ from: fromSq, to: toSq });
      clearSelection();
      return;
    }

    if (result.success) {
      setFeedbackMessage('');
      clearSelection();
      syncSnapshot();
    } else {
      clearSelection();
      setFeedbackMessage(result.message || 'Illegal move.');
    }
  };

  const handleSquareClick = (sq, options = {}) => {
    if (!snapshot) return;
    if (snapshot.isGameOver) {
      setFeedbackMessage(`Game over (${snapshot.statusMessage}). Start a New Game to play again.`);
      return;
    }

    const clickedPiece = snapshot.board[sq];

    if (options.fromDragStart) {
      selectSquare(sq);
      return;
    }

    if (selectedSquare === sq) {
      clearSelection();
      return;
    }

    if (selectedSquare !== null) {
      // Switching selection to another friendly piece
      if (clickedPiece && clickedPiece[0] === snapshot.turn) {
        selectSquare(sq);
        return;
      }
      attemptMove(selectedSquare, sq);
      return;
    }

    if (clickedPiece) {
      selectSquare(sq);
    } else {
      setFeedbackMessage('');
    }
  };

  const handlePieceDrop = (fromSq, toSq) => {
    if (!snapshot) return;
    if (snapshot.isGameOver) {
      setFeedbackMessage(`Game over (${snapshot.statusMessage}). Start a New Game to play again.`);
      return;
    }
    if (fromSq === toSq) {
      return;
    }
    attemptMove(fromSq, toSq);
  };

  const handlePromotionSelect = (promoKey) => {
    if (!pendingPromotion) return;
    const { from, to } = pendingPromotion;
    setPendingPromotion(null);
    attemptMove(from, to, promoKey);
  };

  const handlePromotionCancel = () => {
    setPendingPromotion(null);
    clearSelection();
  };

  const handleNewGame = () => {
    if (!engineRef.current) return;
    engineRef.current.reset();
    clearSelection();
    setPendingPromotion(null);
    setConfirmAction(null);
    setShowResultModal(false);
    setFeedbackMessage('');
    syncSnapshot();
  };

  const handleUndo = () => {
    if (!engineRef.current) return;
    const undone = engineRef.current.undoMove();
    if (undone) {
      clearSelection();
      setPendingPromotion(null);
      setShowResultModal(false);
      setFeedbackMessage('');
      syncSnapshot();
    }
  };

  const handleClaimDraw = () => {
    if (!engineRef.current) return;
    if (engineRef.current.claimDraw()) {
      clearSelection();
      setFeedbackMessage('');
      syncSnapshot();
    }
  };

  const handleConfirmAction = () => {
    if (!engineRef.current || !snapshot) return;
    if (confirmAction === 'resign') {
      engineRef.current.resign(snapshot.turn);
    } else if (confirmAction === 'draw') {
      engineRef.current.acceptDraw();
    }
    setConfirmAction(null);
    clearSelection();
    setFeedbackMessage('');
    syncSnapshot();
  };

  if (wasmError) {
    return (
      <div className="app-shell">
        <div className="error-panel">
          <h1>WebAssembly Chess Core Not Built</h1>
          <p>{wasmError}</p>
          <p className="hint-text">
            Activate the Emscripten SDK and run <code>.\scripts\build_wasm.ps1</code> (Windows) or{' '}
            <code>./scripts/build_wasm.sh</code> (Linux/macOS) to compile{' '}
            <code>chess_core.wasm</code> into <code>frontend/public/wasm/</code>.
          </p>
        </div>
      </div>
    );
  }

  if (!wasmReady || !snapshot) {
    return (
      <div className="app-shell">
        <div className="loading-panel">
          <div className="spinner" aria-hidden="true" />
          <p>Loading C++ WebAssembly Chess Core...</p>
        </div>
      </div>
    );
  }

  const currentTurnName = snapshot.turn === 'w' ? 'White' : 'Black';

  return (
    <div className="app-shell">
      <header className="app-header">
        <div>
          <h1>ChessMind</h1>
          <p className="subtitle">Two-Player Local Chess • C++17 Core compiled to WebAssembly</p>
        </div>
      </header>

      <main className="main-layout">
        <section className="board-section" aria-label="Chessboard area">
          <ChessBoard
            board={snapshot.board}
            flipped={flipped}
            selectedSquare={selectedSquare}
            legalTargets={legalTargets}
            lastMoveFrom={snapshot.lastMoveFrom}
            lastMoveTo={snapshot.lastMoveTo}
            checkedKingSquare={snapshot.checkedKingSquare}
            isGameOver={snapshot.isGameOver}
            onSquareClick={handleSquareClick}
            onPieceDrop={handlePieceDrop}
          />
        </section>

        <aside className="info-section" aria-label="Game information and controls">
          <GameStatus
            turn={snapshot.turn}
            inCheck={snapshot.inCheck}
            isGameOver={snapshot.isGameOver}
            statusMessage={snapshot.statusMessage}
            canClaimDraw={snapshot.canClaimDraw}
            claimableDrawReason={snapshot.claimableDrawReason}
            feedbackMessage={feedbackMessage}
            onClaimDraw={handleClaimDraw}
          />

          <CapturedPieces
            capturedByWhite={snapshot.capturedByWhite}
            capturedByBlack={snapshot.capturedByBlack}
          />

          <MoveHistory moves={snapshot.moveHistory} />

          <div className="panel-card controls-card">
            <div className="controls-grid">
              <button type="button" className="btn btn-primary" onClick={handleNewGame}>
                New Game
              </button>
              <button
                type="button"
                className="btn btn-secondary"
                disabled={snapshot.moveHistory.length === 0}
                onClick={handleUndo}
              >
                Undo Move
              </button>
              <button
                type="button"
                className="btn btn-secondary"
                onClick={() => setFlipped((prev) => !prev)}
              >
                Flip Board
              </button>
              <button
                type="button"
                className="btn btn-secondary"
                disabled={snapshot.isGameOver}
                onClick={() => setConfirmAction('draw')}
              >
                Offer Draw
              </button>
              <button
                type="button"
                className="btn btn-danger btn-span-2"
                disabled={snapshot.isGameOver}
                onClick={() => setConfirmAction('resign')}
              >
                Resign ({currentTurnName})
              </button>
            </div>
          </div>
        </aside>
      </main>

      {pendingPromotion && (
        <PromotionDialog
          turn={snapshot.turn}
          onSelect={handlePromotionSelect}
          onCancel={handlePromotionCancel}
        />
      )}

      {confirmAction === 'resign' && (
        <ConfirmModal
          title="Confirm Resignation"
          message={`Are you sure ${currentTurnName} wants to resign? The opponent will win the game.`}
          confirmLabel={`Resign as ${currentTurnName}`}
          onConfirm={handleConfirmAction}
          onCancel={() => setConfirmAction(null)}
        />
      )}

      {confirmAction === 'draw' && (
        <ConfirmModal
          title="Draw Offer"
          message={`${currentTurnName} offers a draw. Does the opponent accept?`}
          confirmLabel="Accept Draw"
          onConfirm={handleConfirmAction}
          onCancel={() => setConfirmAction(null)}
        />
      )}

      <ResultModal
        isOpen={showResultModal && snapshot.isGameOver}
        statusMessage={snapshot.statusMessage}
        resultReason={snapshot.resultReason}
        onNewGame={handleNewGame}
        onClose={() => setShowResultModal(false)}
      />
    </div>
  );
}

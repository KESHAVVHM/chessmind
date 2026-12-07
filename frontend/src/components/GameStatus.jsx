import React from 'react';

export default function GameStatus({
  turn,
  inCheck,
  isGameOver,
  statusMessage,
  canClaimDraw,
  claimableDrawReason,
  feedbackMessage,
  onClaimDraw
}) {
  const isWhiteTurn = turn === 'w';

  return (
    <div className="status-card">
      <div className="turn-row">
        <span
          className={`turn-badge ${isWhiteTurn ? 'turn-white' : 'turn-black'}`}
          aria-hidden="true"
        />
        <div className="turn-text-group">
          <span className="turn-label">
            {isGameOver ? 'Game Over' : isWhiteTurn ? "White's Turn" : "Black's Turn"}
          </span>
          <span className="status-subtext">{statusMessage}</span>
        </div>
      </div>

      {inCheck && !isGameOver && (
        <div className="banner banner-check" role="alert">
          Check! The {isWhiteTurn ? 'White' : 'Black'} King is under attack.
        </div>
      )}

      {canClaimDraw && !isGameOver && (
        <div className="banner banner-claim">
          <span>Draw available: {claimableDrawReason}</span>
          <button type="button" className="btn btn-claim" onClick={onClaimDraw}>
            Claim Draw
          </button>
        </div>
      )}

      {feedbackMessage && (
        <div className="banner banner-error" role="status">
          {feedbackMessage}
        </div>
      )}
    </div>
  );
}

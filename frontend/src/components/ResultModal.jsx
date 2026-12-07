import React from 'react';

export default function ResultModal({ isOpen, statusMessage, resultReason, onNewGame, onClose }) {
  if (!isOpen) return null;

  return (
    <div className="modal-backdrop" role="dialog" aria-modal="true" aria-label="Game Result">
      <div className="modal-card result-modal">
        <span className="result-tag">Game Complete</span>
        <h2>{statusMessage}</h2>
        <p className="result-reason">{resultReason}</p>
        <div className="modal-actions">
          <button type="button" className="btn btn-primary" onClick={onNewGame}>
            New Game
          </button>
          <button type="button" className="btn btn-secondary" onClick={onClose}>
            Review Board
          </button>
        </div>
      </div>
    </div>
  );
}

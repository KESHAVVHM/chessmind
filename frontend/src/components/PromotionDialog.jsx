import React from 'react';
import PieceIcon from './PieceIcon';

const PROMO_OPTIONS = [
  { key: 'q', label: 'Queen' },
  { key: 'r', label: 'Rook' },
  { key: 'b', label: 'Bishop' },
  { key: 'n', label: 'Knight' }
];

export default function PromotionDialog({ turn, onSelect, onCancel }) {
  const colorPrefix = turn === 'w' ? 'w' : 'b';

  return (
    <div className="modal-backdrop" role="dialog" aria-modal="true" aria-label="Pawn Promotion">
      <div className="modal-card promo-modal">
        <h3>Promote Pawn</h3>
        <p>Choose a piece for pawn promotion:</p>
        <div className="promo-grid">
          {PROMO_OPTIONS.map((opt) => (
            <button
              key={opt.key}
              type="button"
              className="promo-option"
              onClick={() => onSelect(opt.key)}
            >
              <span className="promo-icon">
                <PieceIcon code={`${colorPrefix}${opt.key.toUpperCase()}`} />
              </span>
              <span>{opt.label}</span>
            </button>
          ))}
        </div>
        <button type="button" className="btn btn-secondary modal-cancel" onClick={onCancel}>
          Cancel
        </button>
      </div>
    </div>
  );
}

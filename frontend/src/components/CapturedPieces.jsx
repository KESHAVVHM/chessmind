import React from 'react';
import PieceIcon from './PieceIcon';

const PIECE_VALUES = {
  Q: 9,
  R: 5,
  B: 3,
  N: 3,
  P: 1
};

function sortCaptured(pieces) {
  const order = { Q: 0, R: 1, B: 2, N: 3, P: 4 };
  return [...pieces].sort((a, b) => (order[a[1]] ?? 9) - (order[b[1]] ?? 9));
}

function sumMaterial(pieces) {
  return pieces.reduce((acc, code) => acc + (PIECE_VALUES[code[1]] || 0), 0);
}

export default function CapturedPieces({ capturedByWhite, capturedByBlack }) {
  const whiteScore = sumMaterial(capturedByWhite);
  const blackScore = sumMaterial(capturedByBlack);
  const diff = whiteScore - blackScore;

  return (
    <div className="panel-card captured-card">
      <div className="captured-row">
        <span className="captured-label">White captured</span>
        <div className="captured-icons">
          {sortCaptured(capturedByWhite).map((code, idx) => (
            <span key={`${code}-${idx}`} className="captured-piece">
              <PieceIcon code={code} />
            </span>
          ))}
          {diff > 0 && <span className="material-adv">+{diff}</span>}
          {capturedByWhite.length === 0 && <span className="none-label">—</span>}
        </div>
      </div>

      <div className="captured-row">
        <span className="captured-label">Black captured</span>
        <div className="captured-icons">
          {sortCaptured(capturedByBlack).map((code, idx) => (
            <span key={`${code}-${idx}`} className="captured-piece">
              <PieceIcon code={code} />
            </span>
          ))}
          {diff < 0 && <span className="material-adv">+{Math.abs(diff)}</span>}
          {capturedByBlack.length === 0 && <span className="none-label">—</span>}
        </div>
      </div>
    </div>
  );
}

import React, { useState } from 'react';
import PieceIcon from './PieceIcon';

const FILES = ['a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'];

/**
 * Pure presentation chessboard component.
 * Board coordinates follow C++ core convention: square = rank * 8 + file (0 = a1 .. 63 = h8).
 * Does not contain any chess rule logic; delegates selection/move attempts to parent.
 */
export default function ChessBoard({
  board,
  flipped,
  selectedSquare,
  legalTargets,
  lastMoveFrom,
  lastMoveTo,
  checkedKingSquare,
  isGameOver,
  onSquareClick,
  onPieceDrop
}) {
  const [dragFrom, setDragFrom] = useState(null);
  const [dragOverSquare, setDragOverSquare] = useState(null);

  const ranksOrder = flipped ? [0, 1, 2, 3, 4, 5, 6, 7] : [7, 6, 5, 4, 3, 2, 1, 0];
  const filesOrder = flipped ? [7, 6, 5, 4, 3, 2, 1, 0] : [0, 1, 2, 3, 4, 5, 6, 7];

  const handleDragStart = (e, sq, pieceCode) => {
    if (isGameOver || !pieceCode) {
      e.preventDefault();
      return;
    }
    setDragFrom(sq);
    e.dataTransfer.effectAllowed = 'move';
    e.dataTransfer.setData('text/plain', String(sq));
    onSquareClick(sq, { fromDragStart: true });
  };

  const handleDragOver = (e, sq) => {
    e.preventDefault();
    e.dataTransfer.dropEffect = 'move';
    if (dragOverSquare !== sq) {
      setDragOverSquare(sq);
    }
  };

  const handleDrop = (e, toSq) => {
    e.preventDefault();
    const rawFrom = e.dataTransfer.getData('text/plain');
    const fromSq = rawFrom !== '' ? Number(rawFrom) : dragFrom;
    setDragFrom(null);
    setDragOverSquare(null);
    if (Number.isInteger(fromSq) && fromSq >= 0 && fromSq < 64) {
      onPieceDrop(fromSq, toSq);
    }
  };

  const handleDragEnd = () => {
    setDragFrom(null);
    setDragOverSquare(null);
  };

  return (
    <div className="board-wrapper">
      <div className="chessboard" role="grid" aria-label="Chessboard">
        {ranksOrder.map((rank, rowIdx) =>
          filesOrder.map((file, colIdx) => {
            const sq = rank * 8 + file;
            const pieceCode = board[sq] || '';
            const isLight = (file + rank) % 2 === 1;
            const isSelected = selectedSquare === sq;
            const isLastMove = lastMoveFrom === sq || lastMoveTo === sq;
            const isCheckedKing = checkedKingSquare === sq;
            const isDragTarget = dragOverSquare === sq && dragFrom !== sq;
            const legalInfo = legalTargets.get(sq);

            const classNames = [
              'square',
              isLight ? 'square-light' : 'square-dark',
              isLastMove ? 'square-last-move' : '',
              isSelected ? 'square-selected' : '',
              isCheckedKing ? 'square-check' : '',
              isDragTarget ? 'square-drag-over' : ''
            ]
              .filter(Boolean)
              .join(' ');

            return (
              <div
                key={sq}
                role="gridcell"
                aria-label={`${FILES[file]}${rank + 1}`}
                className={classNames}
                onClick={() => onSquareClick(sq)}
                onDragOver={(e) => handleDragOver(e, sq)}
                onDrop={(e) => handleDrop(e, sq)}
              >
                {colIdx === 0 && (
                  <span className="coord coord-rank">{rank + 1}</span>
                )}
                {rowIdx === 7 && (
                  <span className="coord coord-file">{FILES[file]}</span>
                )}

                {legalInfo && !legalInfo.isCapture && (
                  <span className="legal-dot" aria-hidden="true" />
                )}
                {legalInfo && legalInfo.isCapture && (
                  <span className="legal-capture-ring" aria-hidden="true" />
                )}

                {pieceCode && (
                  <div
                    className={`piece-wrapper ${dragFrom === sq ? 'piece-dragging' : ''}`}
                    draggable={!isGameOver}
                    onDragStart={(e) => handleDragStart(e, sq, pieceCode)}
                    onDragEnd={handleDragEnd}
                  >
                    <PieceIcon code={pieceCode} />
                  </div>
                )}
              </div>
            );
          })
        )}
      </div>
    </div>
  );
}

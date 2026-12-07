import React, { useEffect, useRef } from 'react';

export default function MoveHistory({ moves }) {
  const listRef = useRef(null);

  useEffect(() => {
    if (listRef.current) {
      listRef.current.scrollTop = listRef.current.scrollHeight;
    }
  }, [moves.length]);

  const pairs = [];
  for (let i = 0; i < moves.length; i += 2) {
    pairs.push({
      moveNumber: Math.floor(i / 2) + 1,
      white: moves[i],
      black: moves[i + 1] || ''
    });
  }

  return (
    <div className="panel-card history-card">
      <div className="panel-header">
        <h3>Move History</h3>
        <span className="move-count">{moves.length} plies</span>
      </div>
      <div className="history-list" ref={listRef}>
        {pairs.length === 0 ? (
          <p className="empty-state">No moves played yet. White moves first.</p>
        ) : (
          <table className="history-table">
            <tbody>
              {pairs.map((pair) => (
                <tr key={pair.moveNumber}>
                  <td className="move-num">{pair.moveNumber}.</td>
                  <td className="move-san">{pair.white}</td>
                  <td className="move-san">{pair.black}</td>
                </tr>
              ))}
            </tbody>
          </table>
        )}
      </div>
    </div>
  );
}

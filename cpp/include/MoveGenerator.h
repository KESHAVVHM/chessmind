#pragma once

#include "Board.h"
#include "Move.h"
#include <cstdint>
#include <vector>

namespace chess {

class MoveGenerator {
public:
    // Generates all pseudo-legal moves for board.getSideToMove().
    // Moves may leave the moving side's king in check; castling checks
    // emptiness and attack-free transit squares, and legality is verified via makeMove.
    static void generatePseudoLegalMoves(const Board& board, std::vector<Move>& outMoves);

    // Generates all strictly legal moves for board.getSideToMove().
    // Non-const because it uses fast makeMove/unmakeMove (restoring board completely).
    static void generateLegalMoves(Board& board, std::vector<Move>& outMoves);

    // Generates strictly legal moves originating from a specific square.
    static void generateLegalMovesFrom(Board& board, int fromSquare, std::vector<Move>& outMoves);

    // Generates pseudo-legal moves originating from a specific square (useful for diagnostics).
    static void generatePseudoLegalMovesFrom(const Board& board, int fromSquare, std::vector<Move>& outMoves);

    // Generates legal captures and promotions (foundation for future quiescence search).
    static void generateLegalCaptures(Board& board, std::vector<Move>& outMoves);

    // Perft: counts leaf nodes at the given depth from the current board position.
    static uint64_t perft(Board& board, int depth);

private:
    static void generatePawnMoves(const Board& board, int sq, Color us, std::vector<Move>& outMoves);
    static void generateKnightMoves(const Board& board, int sq, Color us, std::vector<Move>& outMoves);
    static void generateSlidingMoves(const Board& board, int sq, Color us,
                                     const int (*dirs)[2], int numDirs, std::vector<Move>& outMoves);
    static void generateKingMoves(const Board& board, int sq, Color us, std::vector<Move>& outMoves);
};

} // namespace chess

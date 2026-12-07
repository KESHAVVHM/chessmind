#pragma once

#include "Move.h"
#include "Piece.h"
#include "Position.h"
#include <array>
#include <cstdint>
#include <string>

namespace chess {

class Board {
public:
    static constexpr const char* STARTING_FEN =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    Board();

    void clear();
    void loadStartingPosition();
    bool loadFEN(const std::string& fen);
    std::string toFEN() const;

    const Piece& getPieceAt(int sq) const;
    void setPieceAt(int sq, const Piece& piece);

    Color getSideToMove() const { return sideToMove_; }
    void setSideToMove(Color c);

    uint8_t getCastlingRights() const { return castlingRights_; }
    int getEnPassantSquare() const { return enPassantSquare_; }
    int getHalfmoveClock() const { return halfmoveClock_; }
    int getFullmoveNumber() const { return fullmoveNumber_; }
    int getKingSquare(Color c) const;
    uint64_t getZobristHash() const { return zobristHash_; }

    // Repetition key accounts for pieces, side to move, castling rights,
    // and en passant availability only if a legal en passant capture exists.
    uint64_t computeRepetitionKey() const;

    // Fast in-place move execution and reversal (engine-ready, zero board copy).
    void makeMove(const Move& move, UndoInfo& undo);
    void unmakeMove(const UndoInfo& undo);

    // Attack & check queries.
    bool isSquareAttacked(int sq, Color byColor) const;
    bool isInCheck(Color c) const;

    // Material helpers for insufficient material checks and future evaluation.
    int countPieces(Color c, PieceType type) const;

private:
    struct EmptyTag {};
    explicit Board(EmptyTag);

    std::array<Piece, NUM_SQUARES> squares_;
    Color    sideToMove_      = Color::White;
    uint8_t  castlingRights_  = CASTLE_NONE;
    int      enPassantSquare_ = INVALID_SQUARE;
    int      halfmoveClock_   = 0;
    int      fullmoveNumber_  = 1;
    int      kingSquares_[2]  = {INVALID_SQUARE, INVALID_SQUARE};
    uint64_t zobristHash_     = 0;

    void recomputeZobristHash();
    void updateCastlingRightsForMove(int from, int to);
};

} // namespace chess

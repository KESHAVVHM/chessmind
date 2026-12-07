#pragma once

#include "Piece.h"
#include "Position.h"
#include <cstdint>
#include <string>

namespace chess {

enum class MoveFlag : uint8_t {
    Normal         = 0,
    DoublePawnPush = 1,
    KingCastle     = 2,
    QueenCastle    = 3,
    EnPassant      = 4,
    Promotion      = 5
};

struct Move {
    int       from          = INVALID_SQUARE;
    int       to            = INVALID_SQUARE;
    PieceType pieceType     = PieceType::None;
    PieceType capturedType  = PieceType::None;
    PieceType promotionType = PieceType::None;
    MoveFlag  flag          = MoveFlag::Normal;

    constexpr bool isValid() const {
        return Position::isValidSquare(from) && Position::isValidSquare(to);
    }

    constexpr bool isCapture() const {
        return capturedType != PieceType::None || flag == MoveFlag::EnPassant;
    }

    constexpr bool isPromotion() const {
        return flag == MoveFlag::Promotion && promotionType != PieceType::None;
    }

    constexpr bool isCastle() const {
        return flag == MoveFlag::KingCastle || flag == MoveFlag::QueenCastle;
    }

    constexpr bool isEnPassant() const {
        return flag == MoveFlag::EnPassant;
    }

    constexpr bool operator==(const Move& other) const {
        return from == other.from &&
               to == other.to &&
               promotionType == other.promotionType &&
               flag == other.flag;
    }

    constexpr bool operator!=(const Move& other) const {
        return !(*this == other);
    }

    // UCI coordinate string (e.g. "e2e4", "e7e8q").
    std::string toUCI() const;
};

// Minimal snapshot required to reverse Board::makeMove in O(1) without copying the board.
// Designed for both undo functionality and future search-tree make/unmake.
struct UndoInfo {
    Move     move;
    Piece    capturedPiece;
    uint8_t  castlingRights  = CASTLE_NONE;
    int      enPassantSquare = INVALID_SQUARE;
    int      halfmoveClock   = 0;
    int      fullmoveNumber  = 1;
    uint64_t zobristHash     = 0;
    uint64_t repetitionKey   = 0;
    std::string san;
};

} // namespace chess

#pragma once

#include <cstdint>

namespace chess {

enum class Color : uint8_t {
    White = 0,
    Black = 1,
    None  = 2
};

enum class PieceType : uint8_t {
    None   = 0,
    Pawn   = 1,
    Knight = 2,
    Bishop = 3,
    Rook   = 4,
    Queen  = 5,
    King   = 6
};

struct Piece {
    PieceType type  = PieceType::None;
    Color     color = Color::None;

    constexpr bool isEmpty() const { return type == PieceType::None; }

    constexpr bool operator==(const Piece& other) const {
        return type == other.type && color == other.color;
    }

    constexpr bool operator!=(const Piece& other) const {
        return !(*this == other);
    }

    // FEN character representation ('P', 'n', 'K', etc.), '.' for empty.
    char toChar() const;
    static Piece fromChar(char c);

    // Compact code for JS/UI bridge: "wP", "bK", or "" for empty.
    static const char* typeToShortName(PieceType t);
};

constexpr Color oppositeColor(Color c) {
    if (c == Color::White) return Color::Black;
    if (c == Color::Black) return Color::White;
    return Color::None;
}

} // namespace chess

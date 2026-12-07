#pragma once

#include <cstdint>
#include <string>

namespace chess {

// Square indices: 0 = a1, 1 = b1, ..., 7 = h1, 8 = a2, ..., 63 = h8.
constexpr int INVALID_SQUARE = -1;
constexpr int NUM_SQUARES    = 64;

enum CastlingRights : uint8_t {
    CASTLE_NONE       = 0,
    CASTLE_WHITE_KING = 1 << 0,
    CASTLE_WHITE_QUEEN= 1 << 1,
    CASTLE_BLACK_KING = 1 << 2,
    CASTLE_BLACK_QUEEN= 1 << 3,
    CASTLE_ALL        = 0x0F
};

namespace Position {

constexpr int fileOf(int sq) { return sq & 7; }
constexpr int rankOf(int sq) { return sq >> 3; }
constexpr int makeSquare(int file, int rank) { return (rank << 3) | file; }
constexpr bool isValidSquare(int sq) { return sq >= 0 && sq < NUM_SQUARES; }
constexpr bool isValidCoords(int file, int rank) {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

// Square color: 0 = dark square (a1 is dark: file 0 + rank 0 is even), 1 = light square.
constexpr int squareColor(int sq) { return (fileOf(sq) + rankOf(sq)) & 1; }

std::string squareToString(int sq);
int stringToSquare(const std::string& algebraic);

} // namespace Position

} // namespace chess

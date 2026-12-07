#include "Position.h"
#include "Piece.h"
#include <cctype>

namespace chess {

char Piece::toChar() const {
    if (isEmpty()) return '.';
    char c = '.';
    switch (type) {
        case PieceType::Pawn:   c = 'P'; break;
        case PieceType::Knight: c = 'N'; break;
        case PieceType::Bishop: c = 'B'; break;
        case PieceType::Rook:   c = 'R'; break;
        case PieceType::Queen:  c = 'Q'; break;
        case PieceType::King:   c = 'K'; break;
        default:                return '.';
    }
    if (color == Color::Black) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return c;
}

Piece Piece::fromChar(char c) {
    if (c == '.' || c == ' ') return {};
    Color color = std::isupper(static_cast<unsigned char>(c)) ? Color::White : Color::Black;
    char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    PieceType type = PieceType::None;
    switch (upper) {
        case 'P': type = PieceType::Pawn;   break;
        case 'N': type = PieceType::Knight; break;
        case 'B': type = PieceType::Bishop; break;
        case 'R': type = PieceType::Rook;   break;
        case 'Q': type = PieceType::Queen;  break;
        case 'K': type = PieceType::King;   break;
        default:  return {};
    }
    return {type, color};
}

const char* Piece::typeToShortName(PieceType t) {
    switch (t) {
        case PieceType::Pawn:   return "P";
        case PieceType::Knight: return "N";
        case PieceType::Bishop: return "B";
        case PieceType::Rook:   return "R";
        case PieceType::Queen:  return "Q";
        case PieceType::King:   return "K";
        default:                return "";
    }
}

namespace Position {

std::string squareToString(int sq) {
    if (!isValidSquare(sq)) return "-";
    std::string out(2, 'a');
    out[0] = static_cast<char>('a' + fileOf(sq));
    out[1] = static_cast<char>('1' + rankOf(sq));
    return out;
}

int stringToSquare(const std::string& algebraic) {
    if (algebraic.size() != 2) return INVALID_SQUARE;
    char f = static_cast<char>(std::tolower(static_cast<unsigned char>(algebraic[0])));
    char r = algebraic[1];
    if (f < 'a' || f > 'h' || r < '1' || r > '8') return INVALID_SQUARE;
    return makeSquare(f - 'a', r - '1');
}

} // namespace Position

} // namespace chess

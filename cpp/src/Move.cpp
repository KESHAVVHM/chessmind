#include "Move.h"
#include <cctype>

namespace chess {

std::string Move::toUCI() const {
    if (!isValid()) return "0000";
    std::string uci = Position::squareToString(from) + Position::squareToString(to);
    if (isPromotion()) {
        char p = 'q';
        switch (promotionType) {
            case PieceType::Queen:  p = 'q'; break;
            case PieceType::Rook:   p = 'r'; break;
            case PieceType::Bishop: p = 'b'; break;
            case PieceType::Knight: p = 'n'; break;
            default: break;
        }
        uci.push_back(p);
    }
    return uci;
}

} // namespace chess

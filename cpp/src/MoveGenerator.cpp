#include "MoveGenerator.h"

namespace chess {

void MoveGenerator::generatePawnMoves(const Board& board, int sq, Color us, std::vector<Move>& outMoves) {
    const int dir       = (us == Color::White) ? 1 : -1;
    const int startRank = (us == Color::White) ? 1 : 6;
    const int promoRank = (us == Color::White) ? 7 : 0;

    const int f = Position::fileOf(sq);
    const int r = Position::rankOf(sq);
    const int nextRank = r + dir;
    if (nextRank < 0 || nextRank > 7) return;

    auto addPromoMoves = [&](int toSq, PieceType capType) {
        static constexpr PieceType PROMOS[4] = {
            PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight
        };
        for (PieceType pt : PROMOS) {
            Move m;
            m.from          = sq;
            m.to            = toSq;
            m.pieceType     = PieceType::Pawn;
            m.capturedType  = capType;
            m.promotionType = pt;
            m.flag          = MoveFlag::Promotion;
            outMoves.push_back(m);
        }
    };

    // 1. Single pawn push
    int oneStep = Position::makeSquare(f, nextRank);
    if (board.getPieceAt(oneStep).isEmpty()) {
        if (nextRank == promoRank) {
            addPromoMoves(oneStep, PieceType::None);
        } else {
            Move m;
            m.from      = sq;
            m.to        = oneStep;
            m.pieceType = PieceType::Pawn;
            m.flag      = MoveFlag::Normal;
            outMoves.push_back(m);

            // 2. Double pawn push from starting rank
            if (r == startRank) {
                int twoStep = Position::makeSquare(f, r + 2 * dir);
                if (board.getPieceAt(twoStep).isEmpty()) {
                    Move dm;
                    dm.from      = sq;
                    dm.to        = twoStep;
                    dm.pieceType = PieceType::Pawn;
                    dm.flag      = MoveFlag::DoublePawnPush;
                    outMoves.push_back(dm);
                }
            }
        }
    }

    // 3. Diagonal captures & en passant
    const Color them = oppositeColor(us);
    const int epSq   = board.getEnPassantSquare();

    for (int df : {-1, 1}) {
        int cf = f + df;
        if (cf < 0 || cf > 7) continue;
        int targetSq = Position::makeSquare(cf, nextRank);
        const Piece& target = board.getPieceAt(targetSq);

        if (!target.isEmpty() && target.color == them) {
            if (nextRank == promoRank) {
                addPromoMoves(targetSq, target.type);
            } else {
                Move cm;
                cm.from         = sq;
                cm.to           = targetSq;
                cm.pieceType    = PieceType::Pawn;
                cm.capturedType = target.type;
                cm.flag         = MoveFlag::Normal;
                outMoves.push_back(cm);
            }
        } else if (targetSq == epSq && Position::isValidSquare(epSq)) {
            int capPawnSq = Position::makeSquare(cf, r);
            const Piece& capPawn = board.getPieceAt(capPawnSq);
            if (capPawn.color == them && capPawn.type == PieceType::Pawn) {
                Move ep;
                ep.from         = sq;
                ep.to           = targetSq;
                ep.pieceType    = PieceType::Pawn;
                ep.capturedType = PieceType::Pawn;
                ep.flag         = MoveFlag::EnPassant;
                outMoves.push_back(ep);
            }
        }
    }
}

void MoveGenerator::generateKnightMoves(const Board& board, int sq, Color us, std::vector<Move>& outMoves) {
    static constexpr int OFFSETS[8][2] = {
        {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
        { 1, -2}, { 1, 2}, { 2, -1}, { 2, 1}
    };
    const int f = Position::fileOf(sq);
    const int r = Position::rankOf(sq);

    for (const auto& off : OFFSETS) {
        int nf = f + off[0];
        int nr = r + off[1];
        if (!Position::isValidCoords(nf, nr)) continue;

        int toSq = Position::makeSquare(nf, nr);
        const Piece& target = board.getPieceAt(toSq);
        if (target.isEmpty() || target.color != us) {
            Move m;
            m.from         = sq;
            m.to           = toSq;
            m.pieceType    = PieceType::Knight;
            m.capturedType = target.isEmpty() ? PieceType::None : target.type;
            m.flag         = MoveFlag::Normal;
            outMoves.push_back(m);
        }
    }
}

void MoveGenerator::generateSlidingMoves(const Board& board, int sq, Color us,
                                         const int (*dirs)[2], int numDirs, std::vector<Move>& outMoves) {
    const PieceType pt = board.getPieceAt(sq).type;
    const int f = Position::fileOf(sq);
    const int r = Position::rankOf(sq);

    for (int d = 0; d < numDirs; ++d) {
        int cf = f + dirs[d][0];
        int cr = r + dirs[d][1];
        while (Position::isValidCoords(cf, cr)) {
            int toSq = Position::makeSquare(cf, cr);
            const Piece& target = board.getPieceAt(toSq);
            if (target.isEmpty()) {
                Move m;
                m.from      = sq;
                m.to        = toSq;
                m.pieceType = pt;
                m.flag      = MoveFlag::Normal;
                outMoves.push_back(m);
            } else {
                if (target.color != us) {
                    Move m;
                    m.from         = sq;
                    m.to           = toSq;
                    m.pieceType    = pt;
                    m.capturedType = target.type;
                    m.flag         = MoveFlag::Normal;
                    outMoves.push_back(m);
                }
                break;
            }
            cf += dirs[d][0];
            cr += dirs[d][1];
        }
    }
}

void MoveGenerator::generateKingMoves(const Board& board, int sq, Color us, std::vector<Move>& outMoves) {
    const int f = Position::fileOf(sq);
    const int r = Position::rankOf(sq);

    // 1. Standard 1-square king moves
    for (int df = -1; df <= 1; ++df) {
        for (int dr = -1; dr <= 1; ++dr) {
            if (df == 0 && dr == 0) continue;
            int kf = f + df;
            int kr = r + dr;
            if (!Position::isValidCoords(kf, kr)) continue;
            int toSq = Position::makeSquare(kf, kr);
            const Piece& target = board.getPieceAt(toSq);
            if (target.isEmpty() || target.color != us) {
                Move m;
                m.from         = sq;
                m.to           = toSq;
                m.pieceType    = PieceType::King;
                m.capturedType = target.isEmpty() ? PieceType::None : target.type;
                m.flag         = MoveFlag::Normal;
                outMoves.push_back(m);
            }
        }
    }

    // 2. Castling (king must not be in check, transit & target squares unattacked)
    const Color them    = oppositeColor(us);
    const uint8_t rights = board.getCastlingRights();

    if (us == Color::White && sq == 4) {
        if ((rights & CASTLE_WHITE_KING) &&
            board.getPieceAt(7) == Piece{PieceType::Rook, Color::White} &&
            board.getPieceAt(5).isEmpty() &&
            board.getPieceAt(6).isEmpty() &&
            !board.isSquareAttacked(4, them) &&
            !board.isSquareAttacked(5, them) &&
            !board.isSquareAttacked(6, them)) {
            Move m;
            m.from      = 4;
            m.to        = 6;
            m.pieceType = PieceType::King;
            m.flag      = MoveFlag::KingCastle;
            outMoves.push_back(m);
        }
        if ((rights & CASTLE_WHITE_QUEEN) &&
            board.getPieceAt(0) == Piece{PieceType::Rook, Color::White} &&
            board.getPieceAt(3).isEmpty() &&
            board.getPieceAt(2).isEmpty() &&
            board.getPieceAt(1).isEmpty() &&
            !board.isSquareAttacked(4, them) &&
            !board.isSquareAttacked(3, them) &&
            !board.isSquareAttacked(2, them)) {
            Move m;
            m.from      = 4;
            m.to        = 2;
            m.pieceType = PieceType::King;
            m.flag      = MoveFlag::QueenCastle;
            outMoves.push_back(m);
        }
    } else if (us == Color::Black && sq == 60) {
        if ((rights & CASTLE_BLACK_KING) &&
            board.getPieceAt(63) == Piece{PieceType::Rook, Color::Black} &&
            board.getPieceAt(61).isEmpty() &&
            board.getPieceAt(62).isEmpty() &&
            !board.isSquareAttacked(60, them) &&
            !board.isSquareAttacked(61, them) &&
            !board.isSquareAttacked(62, them)) {
            Move m;
            m.from      = 60;
            m.to        = 62;
            m.pieceType = PieceType::King;
            m.flag      = MoveFlag::KingCastle;
            outMoves.push_back(m);
        }
        if ((rights & CASTLE_BLACK_QUEEN) &&
            board.getPieceAt(56) == Piece{PieceType::Rook, Color::Black} &&
            board.getPieceAt(59).isEmpty() &&
            board.getPieceAt(58).isEmpty() &&
            board.getPieceAt(57).isEmpty() &&
            !board.isSquareAttacked(60, them) &&
            !board.isSquareAttacked(59, them) &&
            !board.isSquareAttacked(58, them)) {
            Move m;
            m.from      = 60;
            m.to        = 58;
            m.pieceType = PieceType::King;
            m.flag      = MoveFlag::QueenCastle;
            outMoves.push_back(m);
        }
    }
}

void MoveGenerator::generatePseudoLegalMovesFrom(const Board& board, int sq, std::vector<Move>& outMoves) {
    static constexpr int BISHOP_DIRS[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    static constexpr int ROOK_DIRS[4][2]   = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    static constexpr int QUEEN_DIRS[8][2]  = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };

    const Piece& p = board.getPieceAt(sq);
    if (p.isEmpty() || p.color != board.getSideToMove()) return;

    switch (p.type) {
        case PieceType::Pawn:   generatePawnMoves(board, sq, p.color, outMoves); break;
        case PieceType::Knight: generateKnightMoves(board, sq, p.color, outMoves); break;
        case PieceType::Bishop: generateSlidingMoves(board, sq, p.color, BISHOP_DIRS, 4, outMoves); break;
        case PieceType::Rook:   generateSlidingMoves(board, sq, p.color, ROOK_DIRS, 4, outMoves); break;
        case PieceType::Queen:  generateSlidingMoves(board, sq, p.color, QUEEN_DIRS, 8, outMoves); break;
        case PieceType::King:   generateKingMoves(board, sq, p.color, outMoves); break;
        default: break;
    }
}

void MoveGenerator::generatePseudoLegalMoves(const Board& board, std::vector<Move>& outMoves) {
    outMoves.clear();
    outMoves.reserve(64);
    const Color us = board.getSideToMove();
    for (int sq = 0; sq < NUM_SQUARES; ++sq) {
        const Piece& p = board.getPieceAt(sq);
        if (!p.isEmpty() && p.color == us) {
            generatePseudoLegalMovesFrom(board, sq, outMoves);
        }
    }
}

void MoveGenerator::generateLegalMoves(Board& board, std::vector<Move>& outMoves) {
    std::vector<Move> pseudo;
    generatePseudoLegalMoves(board, pseudo);

    outMoves.clear();
    outMoves.reserve(pseudo.size());

    const Color us = board.getSideToMove();
    UndoInfo undo;
    for (const Move& m : pseudo) {
        board.makeMove(m, undo);
        if (!board.isInCheck(us)) {
            outMoves.push_back(m);
        }
        board.unmakeMove(undo);
    }
}

void MoveGenerator::generateLegalMovesFrom(Board& board, int fromSquare, std::vector<Move>& outMoves) {
    outMoves.clear();
    if (!Position::isValidSquare(fromSquare)) return;

    std::vector<Move> pseudo;
    generatePseudoLegalMovesFrom(board, fromSquare, pseudo);

    const Color us = board.getSideToMove();
    UndoInfo undo;
    for (const Move& m : pseudo) {
        board.makeMove(m, undo);
        if (!board.isInCheck(us)) {
            outMoves.push_back(m);
        }
        board.unmakeMove(undo);
    }
}

void MoveGenerator::generateLegalCaptures(Board& board, std::vector<Move>& outMoves) {
    std::vector<Move> allLegal;
    generateLegalMoves(board, allLegal);
    outMoves.clear();
    for (const Move& m : allLegal) {
        if (m.isCapture() || m.isPromotion()) {
            outMoves.push_back(m);
        }
    }
}

uint64_t MoveGenerator::perft(Board& board, int depth) {
    if (depth <= 0) return 1ULL;

    std::vector<Move> moves;
    generateLegalMoves(board, moves);
    if (depth == 1) {
        return static_cast<uint64_t>(moves.size());
    }

    uint64_t nodes = 0;
    UndoInfo undo;
    for (const Move& m : moves) {
        board.makeMove(m, undo);
        nodes += perft(board, depth - 1);
        board.unmakeMove(undo);
    }
    return nodes;
}

} // namespace chess

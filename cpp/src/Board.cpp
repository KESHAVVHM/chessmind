#include "Board.h"
#include <cctype>
#include <sstream>

namespace chess {

namespace {

struct ZobristTables {
    uint64_t piece[2][7][64]{};
    uint64_t castling[16]{};
    uint64_t epFile[8]{};
    uint64_t sideToMove = 0;

    static constexpr uint64_t splitmix64(uint64_t& state) {
        uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    ZobristTables() {
        uint64_t seed = 0x5468697349734368ULL;
        for (int c = 0; c < 2; ++c) {
            for (int t = 1; t <= 6; ++t) {
                for (int sq = 0; sq < 64; ++sq) {
                    piece[c][t][sq] = splitmix64(seed);
                }
            }
        }
        for (int i = 0; i < 16; ++i) {
            castling[i] = splitmix64(seed);
        }
        for (int f = 0; f < 8; ++f) {
            epFile[f] = splitmix64(seed);
        }
        sideToMove = splitmix64(seed);
    }
};

const ZobristTables& zobrist() {
    static const ZobristTables tables;
    return tables;
}

inline int colorIdx(Color c) {
    return c == Color::White ? 0 : 1;
}

} // namespace

Board::Board() {
    loadStartingPosition();
}

Board::Board(EmptyTag) {
    clear();
}

void Board::clear() {
    squares_.fill(Piece{});
    sideToMove_      = Color::White;
    castlingRights_  = CASTLE_NONE;
    enPassantSquare_ = INVALID_SQUARE;
    halfmoveClock_   = 0;
    fullmoveNumber_  = 1;
    kingSquares_[0]  = INVALID_SQUARE;
    kingSquares_[1]  = INVALID_SQUARE;
    zobristHash_     = 0;
}

void Board::loadStartingPosition() {
    loadFEN(STARTING_FEN);
}

bool Board::loadFEN(const std::string& fen) {
    std::istringstream iss(fen);
    std::string placement, turnStr, castlingStr, epStr;
    int halfmove = 0;
    int fullmove = 1;

    if (!(iss >> placement >> turnStr >> castlingStr >> epStr)) {
        return false;
    }
    if (iss >> halfmove) {
        if (!(iss >> fullmove)) fullmove = 1;
    }

    Board next(EmptyTag{});

    int rank = 7;
    int file = 0;
    for (char ch : placement) {
        if (ch == '/') {
            if (file != 8 || rank == 0) return false;
            --rank;
            file = 0;
        } else if (ch >= '1' && ch <= '8') {
            file += (ch - '0');
            if (file > 8) return false;
        } else {
            if (file >= 8) return false;
            Piece p = Piece::fromChar(ch);
            if (p.isEmpty()) return false;
            int sq = Position::makeSquare(file, rank);
            next.squares_[sq] = p;
            if (p.type == PieceType::King) {
                next.kingSquares_[colorIdx(p.color)] = sq;
            }
            ++file;
        }
    }
    if (rank != 0 || file != 8) return false;

    if (turnStr == "w") next.sideToMove_ = Color::White;
    else if (turnStr == "b") next.sideToMove_ = Color::Black;
    else return false;

    if (castlingStr != "-") {
        for (char c : castlingStr) {
            switch (c) {
                case 'K': next.castlingRights_ |= CASTLE_WHITE_KING;  break;
                case 'Q': next.castlingRights_ |= CASTLE_WHITE_QUEEN; break;
                case 'k': next.castlingRights_ |= CASTLE_BLACK_KING;  break;
                case 'q': next.castlingRights_ |= CASTLE_BLACK_QUEEN; break;
                default:  return false;
            }
        }
    }

    if (epStr != "-") {
        int epSq = Position::stringToSquare(epStr);
        if (!Position::isValidSquare(epSq)) return false;
        next.enPassantSquare_ = epSq;
    }

    next.halfmoveClock_  = (halfmove >= 0) ? halfmove : 0;
    next.fullmoveNumber_ = (fullmove >= 1) ? fullmove : 1;
    next.recomputeZobristHash();

    *this = next;
    return true;
}

std::string Board::toFEN() const {
    std::ostringstream oss;
    for (int rank = 7; rank >= 0; --rank) {
        int emptyCount = 0;
        for (int file = 0; file < 8; ++file) {
            const Piece& p = squares_[Position::makeSquare(file, rank)];
            if (p.isEmpty()) {
                ++emptyCount;
            } else {
                if (emptyCount > 0) {
                    oss << emptyCount;
                    emptyCount = 0;
                }
                oss << p.toChar();
            }
        }
        if (emptyCount > 0) oss << emptyCount;
        if (rank > 0) oss << '/';
    }

    oss << ' ' << (sideToMove_ == Color::White ? 'w' : 'b') << ' ';

    if (castlingRights_ == CASTLE_NONE) {
        oss << '-';
    } else {
        if (castlingRights_ & CASTLE_WHITE_KING)  oss << 'K';
        if (castlingRights_ & CASTLE_WHITE_QUEEN) oss << 'Q';
        if (castlingRights_ & CASTLE_BLACK_KING)  oss << 'k';
        if (castlingRights_ & CASTLE_BLACK_QUEEN) oss << 'q';
    }

    oss << ' ' << (enPassantSquare_ == INVALID_SQUARE ? "-" : Position::squareToString(enPassantSquare_));
    oss << ' ' << halfmoveClock_ << ' ' << fullmoveNumber_;
    return oss.str();
}

const Piece& Board::getPieceAt(int sq) const {
    static const Piece emptyPiece{};
    if (!Position::isValidSquare(sq)) return emptyPiece;
    return squares_[sq];
}

void Board::setPieceAt(int sq, const Piece& piece) {
    if (!Position::isValidSquare(sq)) return;
    const Piece& old = squares_[sq];
    if (!old.isEmpty()) {
        zobristHash_ ^= zobrist().piece[colorIdx(old.color)][static_cast<int>(old.type)][sq];
        if (old.type == PieceType::King && kingSquares_[colorIdx(old.color)] == sq) {
            kingSquares_[colorIdx(old.color)] = INVALID_SQUARE;
        }
    }
    squares_[sq] = piece;
    if (!piece.isEmpty()) {
        zobristHash_ ^= zobrist().piece[colorIdx(piece.color)][static_cast<int>(piece.type)][sq];
        if (piece.type == PieceType::King) {
            kingSquares_[colorIdx(piece.color)] = sq;
        }
    }
}

void Board::setSideToMove(Color c) {
    if (c != sideToMove_ && (c == Color::White || c == Color::Black)) {
        sideToMove_ = c;
        zobristHash_ ^= zobrist().sideToMove;
    }
}

int Board::getKingSquare(Color c) const {
    if (c != Color::White && c != Color::Black) return INVALID_SQUARE;
    return kingSquares_[colorIdx(c)];
}

void Board::recomputeZobristHash() {
    uint64_t h = 0;
    const auto& z = zobrist();
    for (int sq = 0; sq < NUM_SQUARES; ++sq) {
        const Piece& p = squares_[sq];
        if (!p.isEmpty()) {
            h ^= z.piece[colorIdx(p.color)][static_cast<int>(p.type)][sq];
        }
    }
    h ^= z.castling[castlingRights_ & 0x0F];
    if (Position::isValidSquare(enPassantSquare_)) {
        h ^= z.epFile[Position::fileOf(enPassantSquare_)];
    }
    if (sideToMove_ == Color::Black) {
        h ^= z.sideToMove;
    }
    zobristHash_ = h;
}

uint64_t Board::computeRepetitionKey() const {
    uint64_t key = zobristHash_;
    if (Position::isValidSquare(enPassantSquare_)) {
        // Under FIDE rules, en passant availability only distinguishes two positions
        // if an enemy pawn can actually legally capture en passant.
        bool legalEpExists = false;
        int epFile = Position::fileOf(enPassantSquare_);
        int epRank = Position::rankOf(enPassantSquare_);
        int pawnRank = (sideToMove_ == Color::White) ? epRank - 1 : epRank + 1;
        int capSq = Position::makeSquare(epFile, pawnRank);

        Board copy = *this;
        for (int df : {-1, 1}) {
            int adjFile = epFile + df;
            if (!Position::isValidCoords(adjFile, pawnRank)) continue;
            int fromSq = Position::makeSquare(adjFile, pawnRank);
            const Piece& p = squares_[fromSq];
            if (p.color == sideToMove_ && p.type == PieceType::Pawn) {
                Move epMove;
                epMove.from = fromSq;
                epMove.to = enPassantSquare_;
                epMove.pieceType = PieceType::Pawn;
                epMove.capturedType = PieceType::Pawn;
                epMove.flag = MoveFlag::EnPassant;

                UndoInfo undo;
                copy.makeMove(epMove, undo);
                bool illegal = copy.isInCheck(sideToMove_);
                copy.unmakeMove(undo);
                if (!illegal && squares_[capSq].type == PieceType::Pawn) {
                    legalEpExists = true;
                    break;
                }
            }
        }
        if (!legalEpExists) {
            key ^= zobrist().epFile[epFile];
        }
    }
    return key;
}

void Board::updateCastlingRightsForMove(int from, int to) {
    // Squares: a1=0, e1=4, h1=7, a8=56, e8=60, h8=63
    if (from == 4 || to == 4)   castlingRights_ &= ~(CASTLE_WHITE_KING | CASTLE_WHITE_QUEEN);
    if (from == 7 || to == 7)   castlingRights_ &= ~CASTLE_WHITE_KING;
    if (from == 0 || to == 0)   castlingRights_ &= ~CASTLE_WHITE_QUEEN;
    if (from == 60 || to == 60) castlingRights_ &= ~(CASTLE_BLACK_KING | CASTLE_BLACK_QUEEN);
    if (from == 63 || to == 63) castlingRights_ &= ~CASTLE_BLACK_KING;
    if (from == 56 || to == 56) castlingRights_ &= ~CASTLE_BLACK_QUEEN;
}

void Board::makeMove(const Move& move, UndoInfo& undo) {
    const auto& z = zobrist();

    undo.move            = move;
    undo.castlingRights  = castlingRights_;
    undo.enPassantSquare = enPassantSquare_;
    undo.halfmoveClock   = halfmoveClock_;
    undo.fullmoveNumber  = fullmoveNumber_;
    undo.zobristHash     = zobristHash_;

    const Color us = sideToMove_;
    const int usIdx = colorIdx(us);
    const Piece movingPiece = squares_[move.from];

    // Remove moving piece from origin
    zobristHash_ ^= z.piece[usIdx][static_cast<int>(movingPiece.type)][move.from];
    squares_[move.from] = Piece{};

    // Handle capture (including en passant)
    if (move.flag == MoveFlag::EnPassant) {
        int capSq = Position::makeSquare(Position::fileOf(move.to), Position::rankOf(move.from));
        undo.capturedPiece = squares_[capSq];
        if (!undo.capturedPiece.isEmpty()) {
            zobristHash_ ^= z.piece[colorIdx(undo.capturedPiece.color)]
                                   [static_cast<int>(undo.capturedPiece.type)][capSq];
            squares_[capSq] = Piece{};
        }
    } else {
        undo.capturedPiece = squares_[move.to];
        if (!undo.capturedPiece.isEmpty()) {
            zobristHash_ ^= z.piece[colorIdx(undo.capturedPiece.color)]
                                   [static_cast<int>(undo.capturedPiece.type)][move.to];
        }
    }

    // Place piece (promoted or original) on destination
    Piece placedPiece = movingPiece;
    if (move.isPromotion()) {
        placedPiece.type = move.promotionType;
    }
    squares_[move.to] = placedPiece;
    zobristHash_ ^= z.piece[usIdx][static_cast<int>(placedPiece.type)][move.to];

    if (placedPiece.type == PieceType::King) {
        kingSquares_[usIdx] = move.to;
    }

    // Handle castling rook movement
    if (move.flag == MoveFlag::KingCastle) {
        int rank = Position::rankOf(move.from);
        int rookFrom = Position::makeSquare(7, rank);
        int rookTo   = Position::makeSquare(5, rank);
        Piece rook   = squares_[rookFrom];
        squares_[rookFrom] = Piece{};
        squares_[rookTo]   = rook;
        zobristHash_ ^= z.piece[usIdx][static_cast<int>(PieceType::Rook)][rookFrom];
        zobristHash_ ^= z.piece[usIdx][static_cast<int>(PieceType::Rook)][rookTo];
    } else if (move.flag == MoveFlag::QueenCastle) {
        int rank = Position::rankOf(move.from);
        int rookFrom = Position::makeSquare(0, rank);
        int rookTo   = Position::makeSquare(3, rank);
        Piece rook   = squares_[rookFrom];
        squares_[rookFrom] = Piece{};
        squares_[rookTo]   = rook;
        zobristHash_ ^= z.piece[usIdx][static_cast<int>(PieceType::Rook)][rookFrom];
        zobristHash_ ^= z.piece[usIdx][static_cast<int>(PieceType::Rook)][rookTo];
    }

    // Update castling rights
    zobristHash_ ^= z.castling[castlingRights_ & 0x0F];
    updateCastlingRightsForMove(move.from, move.to);
    zobristHash_ ^= z.castling[castlingRights_ & 0x0F];

    // Update en passant square
    if (Position::isValidSquare(enPassantSquare_)) {
        zobristHash_ ^= z.epFile[Position::fileOf(enPassantSquare_)];
    }
    if (move.flag == MoveFlag::DoublePawnPush) {
        enPassantSquare_ = (move.from + move.to) / 2;
        zobristHash_ ^= z.epFile[Position::fileOf(enPassantSquare_)];
    } else {
        enPassantSquare_ = INVALID_SQUARE;
    }

    // Halfmove clock and fullmove counter
    if (movingPiece.type == PieceType::Pawn || move.isCapture()) {
        halfmoveClock_ = 0;
    } else {
        ++halfmoveClock_;
    }

    if (us == Color::Black) {
        ++fullmoveNumber_;
    }

    sideToMove_ = oppositeColor(us);
    zobristHash_ ^= z.sideToMove;
}

void Board::unmakeMove(const UndoInfo& undo) {
    const Move& move = undo.move;

    sideToMove_      = oppositeColor(sideToMove_);
    const Color us   = sideToMove_;
    const int usIdx  = colorIdx(us);

    // Reverse castling rook movement
    if (move.flag == MoveFlag::KingCastle) {
        int rank = Position::rankOf(move.from);
        int rookFrom = Position::makeSquare(7, rank);
        int rookTo   = Position::makeSquare(5, rank);
        squares_[rookFrom] = squares_[rookTo];
        squares_[rookTo]   = Piece{};
    } else if (move.flag == MoveFlag::QueenCastle) {
        int rank = Position::rankOf(move.from);
        int rookFrom = Position::makeSquare(0, rank);
        int rookTo   = Position::makeSquare(3, rank);
        squares_[rookFrom] = squares_[rookTo];
        squares_[rookTo]   = Piece{};
    }

    // Restore moving piece on origin (undoing promotion if applicable)
    Piece restoredPiece = squares_[move.to];
    if (move.isPromotion()) {
        restoredPiece.type = PieceType::Pawn;
    }
    squares_[move.from] = restoredPiece;

    if (restoredPiece.type == PieceType::King) {
        kingSquares_[usIdx] = move.from;
    }

    // Restore captured piece
    if (move.flag == MoveFlag::EnPassant) {
        squares_[move.to] = Piece{};
        int capSq = Position::makeSquare(Position::fileOf(move.to), Position::rankOf(move.from));
        squares_[capSq] = undo.capturedPiece;
    } else {
        squares_[move.to] = undo.capturedPiece;
    }

    castlingRights_  = undo.castlingRights;
    enPassantSquare_ = undo.enPassantSquare;
    halfmoveClock_   = undo.halfmoveClock;
    fullmoveNumber_  = undo.fullmoveNumber;
    zobristHash_     = undo.zobristHash;
}

bool Board::isSquareAttacked(int sq, Color byColor) const {
    if (!Position::isValidSquare(sq)) return false;
    const int f = Position::fileOf(sq);
    const int r = Position::rankOf(sq);

    // 1. Pawn attacks
    // A White pawn attacks +1 rank, +/-1 file, so from sq look -1 rank.
    int pawnSourceRank = (byColor == Color::White) ? (r - 1) : (r + 1);
    if (pawnSourceRank >= 0 && pawnSourceRank < 8) {
        for (int df : {-1, 1}) {
            int pf = f + df;
            if (pf >= 0 && pf < 8) {
                const Piece& p = squares_[Position::makeSquare(pf, pawnSourceRank)];
                if (p.color == byColor && p.type == PieceType::Pawn) return true;
            }
        }
    }

    // 2. Knight attacks
    static constexpr int KNIGHT_OFFSETS[8][2] = {
        {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
        { 1, -2}, { 1, 2}, { 2, -1}, { 2, 1}
    };
    for (const auto& off : KNIGHT_OFFSETS) {
        int nf = f + off[0];
        int nr = r + off[1];
        if (Position::isValidCoords(nf, nr)) {
            const Piece& p = squares_[Position::makeSquare(nf, nr)];
            if (p.color == byColor && p.type == PieceType::Knight) return true;
        }
    }

    // 3. King attacks
    for (int df = -1; df <= 1; ++df) {
        for (int dr = -1; dr <= 1; ++dr) {
            if (df == 0 && dr == 0) continue;
            int kf = f + df;
            int kr = r + dr;
            if (Position::isValidCoords(kf, kr)) {
                const Piece& p = squares_[Position::makeSquare(kf, kr)];
                if (p.color == byColor && p.type == PieceType::King) return true;
            }
        }
    }

    // 4. Orthogonal sliding attacks (Rook / Queen)
    static constexpr int ORTHO_DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (const auto& dir : ORTHO_DIRS) {
        int cf = f + dir[0];
        int cr = r + dir[1];
        while (Position::isValidCoords(cf, cr)) {
            const Piece& p = squares_[Position::makeSquare(cf, cr)];
            if (!p.isEmpty()) {
                if (p.color == byColor &&
                    (p.type == PieceType::Rook || p.type == PieceType::Queen)) {
                    return true;
                }
                break;
            }
            cf += dir[0];
            cr += dir[1];
        }
    }

    // 5. Diagonal sliding attacks (Bishop / Queen)
    static constexpr int DIAG_DIRS[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (const auto& dir : DIAG_DIRS) {
        int cf = f + dir[0];
        int cr = r + dir[1];
        while (Position::isValidCoords(cf, cr)) {
            const Piece& p = squares_[Position::makeSquare(cf, cr)];
            if (!p.isEmpty()) {
                if (p.color == byColor &&
                    (p.type == PieceType::Bishop || p.type == PieceType::Queen)) {
                    return true;
                }
                break;
            }
            cf += dir[0];
            cr += dir[1];
        }
    }

    return false;
}

bool Board::isInCheck(Color c) const {
    int kSq = getKingSquare(c);
    if (!Position::isValidSquare(kSq)) return false;
    return isSquareAttacked(kSq, oppositeColor(c));
}

int Board::countPieces(Color c, PieceType type) const {
    int count = 0;
    for (const Piece& p : squares_) {
        if (p.color == c && p.type == type) {
            ++count;
        }
    }
    return count;
}

} // namespace chess

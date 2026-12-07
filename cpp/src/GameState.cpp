#include "GameState.h"
#include <cctype>
#include <cstdlib>

namespace chess {

GameState::GameState() {
    reset();
}

void GameState::reset() {
    board_.loadStartingPosition();
    result_ = GameResult::Ongoing;
    history_.clear();
    sanHistory_.clear();
    repetitionHistory_.clear();
    repetitionCounts_.clear();
    capturedByWhite_.clear();
    capturedByBlack_.clear();

    uint64_t initialKey = board_.computeRepetitionKey();
    repetitionHistory_.push_back(initialKey);
    repetitionCounts_[initialKey] = 1;
}

bool GameState::loadFEN(const std::string& fen) {
    Board temp;
    if (!temp.loadFEN(fen)) return false;

    board_ = temp;
    result_ = GameResult::Ongoing;
    history_.clear();
    sanHistory_.clear();
    repetitionHistory_.clear();
    repetitionCounts_.clear();
    capturedByWhite_.clear();
    capturedByBlack_.clear();

    uint64_t initialKey = board_.computeRepetitionKey();
    repetitionHistory_.push_back(initialKey);
    repetitionCounts_[initialKey] = 1;

    evaluateGameEndState();
    return true;
}

PieceType GameState::parsePromotionType(const std::string& promo) {
    if (promo.empty()) return PieceType::None;
    char c = static_cast<char>(std::tolower(static_cast<unsigned char>(promo[0])));
    switch (c) {
        case 'q': return PieceType::Queen;
        case 'r': return PieceType::Rook;
        case 'b': return PieceType::Bishop;
        case 'n': return PieceType::Knight;
        default:  return PieceType::None;
    }
}

MoveResult GameState::tryMoveAlgebraic(const std::string& fromSq, const std::string& toSq,
                                       const std::string& promotionChar) {
    int from = Position::stringToSquare(fromSq);
    int to   = Position::stringToSquare(toSq);
    PieceType promo = parsePromotionType(promotionChar);
    return tryMove(from, to, promo);
}

MoveResult GameState::tryMove(int from, int to, PieceType promotionType) {
    MoveResult res;

    if (isGameOver()) {
        res.reason  = IllegalMoveReason::GameAlreadyOver;
        res.message = "The game is already over (" + getResultReason() + "). Start a new game to continue.";
        return res;
    }

    if (!Position::isValidSquare(from) || !Position::isValidSquare(to)) {
        res.reason  = IllegalMoveReason::InvalidSquare;
        res.message = "Invalid board square specified.";
        return res;
    }

    const Piece& moving = board_.getPieceAt(from);
    if (moving.isEmpty()) {
        res.reason  = IllegalMoveReason::NoPieceOnSquare;
        res.message = "No piece on the selected square.";
        return res;
    }

    const Color turn = board_.getSideToMove();
    if (moving.color != turn) {
        res.reason  = IllegalMoveReason::WrongTurn;
        res.message = std::string("Wrong turn: it is ") +
                      (turn == Color::White ? "White's" : "Black's") + " turn to move.";
        return res;
    }

    if (from == to) {
        res.reason  = IllegalMoveReason::PieceCannotMoveThere;
        res.message = "Illegal move: piece must move to a different square.";
        return res;
    }

    // Generate all legal moves for the current position (needed both for move lookup and SAN disambiguation)
    std::vector<Move> allLegalMoves;
    MoveGenerator::generateLegalMoves(board_, allLegalMoves);

    std::vector<Move> matchingLegal;
    for (const Move& m : allLegalMoves) {
        if (m.from == from && m.to == to) {
            matchingLegal.push_back(m);
        }
    }

    if (!matchingLegal.empty()) {
        // Check if this move is a pawn promotion
        bool isPromo = matchingLegal[0].isPromotion();
        Move chosenMove;
        if (isPromo) {
            if (promotionType == PieceType::None) {
                res.needsPromotion = true;
                res.reason         = IllegalMoveReason::MissingPromotion;
                res.message        = "Select a promotion piece (Queen, Rook, Bishop, or Knight).";
                return res;
            }
            bool found = false;
            for (const Move& m : matchingLegal) {
                if (m.promotionType == promotionType) {
                    chosenMove = m;
                    found = true;
                    break;
                }
            }
            if (!found) {
                res.reason  = IllegalMoveReason::PieceCannotMoveThere;
                res.message = "Invalid promotion piece choice.";
                return res;
            }
        } else {
            chosenMove = matchingLegal[0];
        }

        // Execute the legal move
        UndoInfo undo;
        board_.makeMove(chosenMove, undo);
        uint64_t repKey = board_.computeRepetitionKey();
        undo.repetitionKey = repKey;

        // Track captured piece
        if (!undo.capturedPiece.isEmpty()) {
            if (turn == Color::White) {
                capturedByWhite_.push_back(undo.capturedPiece);
            } else {
                capturedByBlack_.push_back(undo.capturedPiece);
            }
        }

        // Update repetition tracking
        repetitionHistory_.push_back(repKey);
        repetitionCounts_[repKey]++;

        // Check opponent's status for SAN '+' / '#' and game result
        bool opponentInCheck = board_.isInCheck(board_.getSideToMove());
        std::vector<Move> opponentLegal;
        MoveGenerator::generateLegalMoves(board_, opponentLegal);
        bool givesCheckmate = opponentInCheck && opponentLegal.empty();

        std::string san = buildSAN(chosenMove, allLegalMoves, opponentInCheck, givesCheckmate);
        undo.san = san;

        history_.push_back(undo);
        sanHistory_.push_back(san);

        // Evaluate game end conditions
        if (givesCheckmate) {
            result_ = (turn == Color::White) ? GameResult::CheckmateWhiteWins
                                             : GameResult::CheckmateBlackWins;
        } else if (opponentLegal.empty()) {
            result_ = GameResult::Stalemate;
        } else if (isInsufficientMaterial()) {
            result_ = GameResult::DrawInsufficientMaterial;
        } else if (isFivefoldRepetition()) {
            result_ = GameResult::DrawThreefoldRepetition;
        } else if (isSeventyFiveMoveRule()) {
            result_ = GameResult::DrawFiftyMoveRule;
        } else {
            result_ = GameResult::Ongoing;
        }

        res.success = true;
        res.move    = chosenMove;
        res.san     = san;
        res.message = san;
        return res;
    }

    // No legal move matched: diagnose WHY so the user gets clear educational feedback.
    std::vector<Move> pseudoFrom;
    MoveGenerator::generatePseudoLegalMovesFrom(board_, from, pseudoFrom);

    bool matchedPseudo = false;
    for (const Move& pm : pseudoFrom) {
        if (pm.to == to) {
            matchedPseudo = true;
            break;
        }
    }

    if (matchedPseudo) {
        res.reason = IllegalMoveReason::KingInCheck;
        if (isInCheck()) {
            res.message = "Illegal move: your king is in check and this move does not resolve it.";
        } else {
            res.message = "Illegal move: this move would leave your king in check.";
        }
    } else {
        res.reason = IllegalMoveReason::PieceCannotMoveThere;
        // Provide helpful specific feedback for castling attempt while in check or blocked
        if (moving.type == PieceType::King && std::abs(Position::fileOf(to) - Position::fileOf(from)) == 2) {
            if (isInCheck()) {
                res.reason  = IllegalMoveReason::KingInCheck;
                res.message = "Illegal move: you cannot castle while your king is in check.";
            } else {
                res.message = "Illegal move: castling is not permitted (pieces in the way, squares attacked, or castling rights lost).";
            }
        } else {
            res.message = std::string("Illegal move: that ") +
                          Piece::typeToShortName(moving.type) +
                          " (" + Position::squareToString(from) + " to " + Position::squareToString(to) +
                          ") cannot move there.";
        }
    }

    return res;
}

bool GameState::undoLastMove() {
    if (history_.empty()) return false;

    UndoInfo last = history_.back();
    history_.pop_back();
    sanHistory_.pop_back();

    // Decrement repetition count for the state we are leaving
    uint64_t leavingKey = repetitionHistory_.back();
    repetitionHistory_.pop_back();
    auto it = repetitionCounts_.find(leavingKey);
    if (it != repetitionCounts_.end()) {
        if (--(it->second) <= 0) {
            repetitionCounts_.erase(it);
        }
    }

    board_.unmakeMove(last);

    // Restore captured piece lists
    if (!last.capturedPiece.isEmpty()) {
        if (board_.getSideToMove() == Color::White) {
            if (!capturedByWhite_.empty()) capturedByWhite_.pop_back();
        } else {
            if (!capturedByBlack_.empty()) capturedByBlack_.pop_back();
        }
    }

    result_ = GameResult::Ongoing;
    return true;
}

void GameState::evaluateGameEndState() {
    std::vector<Move> legalMoves;
    MoveGenerator::generateLegalMoves(board_, legalMoves);

    if (legalMoves.empty()) {
        if (board_.isInCheck(board_.getSideToMove())) {
            result_ = (board_.getSideToMove() == Color::White)
                          ? GameResult::CheckmateBlackWins
                          : GameResult::CheckmateWhiteWins;
        } else {
            result_ = GameResult::Stalemate;
        }
    } else if (isInsufficientMaterial()) {
        result_ = GameResult::DrawInsufficientMaterial;
    } else if (isFivefoldRepetition()) {
        result_ = GameResult::DrawThreefoldRepetition;
    } else if (isSeventyFiveMoveRule()) {
        result_ = GameResult::DrawFiftyMoveRule;
    } else {
        result_ = GameResult::Ongoing;
    }
}

bool GameState::isInsufficientMaterial() const {
    // Pawns, Rooks, or Queens can always deliver checkmate.
    if (board_.countPieces(Color::White, PieceType::Pawn) > 0 ||
        board_.countPieces(Color::Black, PieceType::Pawn) > 0 ||
        board_.countPieces(Color::White, PieceType::Rook) > 0 ||
        board_.countPieces(Color::Black, PieceType::Rook) > 0 ||
        board_.countPieces(Color::White, PieceType::Queen) > 0 ||
        board_.countPieces(Color::Black, PieceType::Queen) > 0) {
        return false;
    }

    int wn = board_.countPieces(Color::White, PieceType::Knight);
    int wb = board_.countPieces(Color::White, PieceType::Bishop);
    int bn = board_.countPieces(Color::Black, PieceType::Knight);
    int bb = board_.countPieces(Color::Black, PieceType::Bishop);

    int totalMinors = wn + wb + bn + bb;

    // K vs K, K+B vs K, K+N vs K
    if (totalMinors <= 1) return true;

    // K+B vs K+B when both bishops are on the same square color
    if (totalMinors == 2 && wb == 1 && bb == 1) {
        int whiteBishopSq = INVALID_SQUARE;
        int blackBishopSq = INVALID_SQUARE;
        for (int sq = 0; sq < NUM_SQUARES; ++sq) {
            const Piece& p = board_.getPieceAt(sq);
            if (p.type == PieceType::Bishop) {
                if (p.color == Color::White) whiteBishopSq = sq;
                else blackBishopSq = sq;
            }
        }
        if (Position::isValidSquare(whiteBishopSq) && Position::isValidSquare(blackBishopSq)) {
            return Position::squareColor(whiteBishopSq) == Position::squareColor(blackBishopSq);
        }
    }

    return false;
}

int GameState::getRepetitionCount() const {
    if (repetitionHistory_.empty()) return 0;
    auto it = repetitionCounts_.find(repetitionHistory_.back());
    return (it != repetitionCounts_.end()) ? it->second : 0;
}

bool GameState::isThreefoldRepetition() const {
    return getRepetitionCount() >= 3;
}

bool GameState::isFivefoldRepetition() const {
    return getRepetitionCount() >= 5;
}

bool GameState::isFiftyMoveRule() const {
    return board_.getHalfmoveClock() >= 100;
}

bool GameState::isSeventyFiveMoveRule() const {
    return board_.getHalfmoveClock() >= 150;
}

bool GameState::canClaimThreefoldRepetition() const {
    return !isGameOver() && isThreefoldRepetition();
}

bool GameState::canClaimFiftyMoveRule() const {
    return !isGameOver() && isFiftyMoveRule();
}

bool GameState::canClaimDraw() const {
    return canClaimThreefoldRepetition() || canClaimFiftyMoveRule();
}

std::string GameState::getClaimableDrawReason() const {
    if (canClaimThreefoldRepetition()) return "Threefold repetition";
    if (canClaimFiftyMoveRule()) return "Fifty-move rule";
    return "";
}

bool GameState::claimDraw() {
    if (isGameOver()) return false;
    if (isThreefoldRepetition()) {
        result_ = GameResult::DrawThreefoldRepetition;
        return true;
    }
    if (isFiftyMoveRule()) {
        result_ = GameResult::DrawFiftyMoveRule;
        return true;
    }
    return false;
}

bool GameState::acceptDrawAgreement() {
    if (isGameOver()) return false;
    result_ = GameResult::DrawAgreement;
    return true;
}

bool GameState::resign(Color resigningSide) {
    if (isGameOver()) return false;
    if (resigningSide == Color::White) {
        result_ = GameResult::ResignedWhite;
        return true;
    }
    if (resigningSide == Color::Black) {
        result_ = GameResult::ResignedBlack;
        return true;
    }
    return false;
}

int GameState::getCheckedKingSquare() const {
    Color turn = board_.getSideToMove();
    if (board_.isInCheck(turn)) {
        return board_.getKingSquare(turn);
    }
    return INVALID_SQUARE;
}

std::string GameState::getStatusMessage() const {
    switch (result_) {
        case GameResult::Ongoing: {
            std::string turn = (board_.getSideToMove() == Color::White) ? "White's turn" : "Black's turn";
            if (isInCheck()) return turn + " (Check!)";
            return turn;
        }
        case GameResult::CheckmateWhiteWins:       return "Checkmate! White wins";
        case GameResult::CheckmateBlackWins:       return "Checkmate! Black wins";
        case GameResult::Stalemate:                return "Draw by stalemate";
        case GameResult::DrawThreefoldRepetition:  return "Draw by threefold repetition";
        case GameResult::DrawInsufficientMaterial: return "Draw by insufficient material";
        case GameResult::DrawFiftyMoveRule:        return "Draw by the 50-move rule";
        case GameResult::DrawAgreement:            return "Draw by agreement";
        case GameResult::ResignedWhite:            return "White resigned — Black wins";
        case GameResult::ResignedBlack:            return "Black resigned — White wins";
    }
    return "";
}

std::string GameState::getResultReason() const {
    switch (result_) {
        case GameResult::Ongoing:                  return "Game in progress";
        case GameResult::CheckmateWhiteWins:       return "Black's king is in checkmate";
        case GameResult::CheckmateBlackWins:       return "White's king is in checkmate";
        case GameResult::Stalemate:                return "The player to move has no legal moves and is not in check";
        case GameResult::DrawThreefoldRepetition:  return "The same position occurred three or more times";
        case GameResult::DrawInsufficientMaterial: return "Neither side has sufficient material to force checkmate";
        case GameResult::DrawFiftyMoveRule:        return "Fifty consecutive moves played without a pawn move or capture";
        case GameResult::DrawAgreement:            return "Both players agreed to a draw";
        case GameResult::ResignedWhite:            return "White resigned the game";
        case GameResult::ResignedBlack:            return "Black resigned the game";
    }
    return "";
}

std::vector<Move> GameState::getLegalMovesFrom(int fromSquare) {
    if (isGameOver()) return {};
    std::vector<Move> moves;
    MoveGenerator::generateLegalMovesFrom(board_, fromSquare, moves);
    return moves;
}

int GameState::getLastMoveFrom() const {
    return history_.empty() ? INVALID_SQUARE : history_.back().move.from;
}

int GameState::getLastMoveTo() const {
    return history_.empty() ? INVALID_SQUARE : history_.back().move.to;
}

std::string GameState::buildSAN(const Move& move, const std::vector<Move>& allLegalMoves,
                                bool givesCheck, bool givesCheckmate) const {
    std::string san;

    if (move.flag == MoveFlag::KingCastle) {
        san = "O-O";
    } else if (move.flag == MoveFlag::QueenCastle) {
        san = "O-O-O";
    } else if (move.pieceType == PieceType::Pawn) {
        if (move.isCapture()) {
            san.push_back(static_cast<char>('a' + Position::fileOf(move.from)));
            san.push_back('x');
        }
        san += Position::squareToString(move.to);
        if (move.isPromotion()) {
            san.push_back('=');
            san += Piece::typeToShortName(move.promotionType);
        }
    } else {
        san += Piece::typeToShortName(move.pieceType);

        // Disambiguation: check if any other legal move of the same piece type targets the same square
        bool ambiguous = false;
        bool sameFile  = false;
        bool sameRank  = false;
        for (const Move& other : allLegalMoves) {
            if (other.from != move.from &&
                other.pieceType == move.pieceType &&
                other.to == move.to) {
                ambiguous = true;
                if (Position::fileOf(other.from) == Position::fileOf(move.from)) {
                    sameFile = true;
                }
                if (Position::rankOf(other.from) == Position::rankOf(move.from)) {
                    sameRank = true;
                }
            }
        }
        if (ambiguous) {
            if (!sameFile) {
                san.push_back(static_cast<char>('a' + Position::fileOf(move.from)));
            } else if (!sameRank) {
                san.push_back(static_cast<char>('1' + Position::rankOf(move.from)));
            } else {
                san.push_back(static_cast<char>('a' + Position::fileOf(move.from)));
                san.push_back(static_cast<char>('1' + Position::rankOf(move.from)));
            }
        }

        if (move.isCapture()) {
            san.push_back('x');
        }
        san += Position::squareToString(move.to);
    }

    if (givesCheckmate) {
        san.push_back('#');
    } else if (givesCheck) {
        san.push_back('+');
    }

    return san;
}

} // namespace chess

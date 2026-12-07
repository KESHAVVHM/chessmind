#pragma once

#include "Board.h"
#include "Move.h"
#include "MoveGenerator.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace chess {

enum class GameResult : uint8_t {
    Ongoing                 = 0,
    CheckmateWhiteWins      = 1,
    CheckmateBlackWins      = 2,
    Stalemate               = 3,
    DrawThreefoldRepetition = 4,
    DrawInsufficientMaterial= 5,
    DrawFiftyMoveRule       = 6,
    DrawAgreement           = 7,
    ResignedWhite           = 8, // White resigned -> Black wins
    ResignedBlack           = 9  // Black resigned -> White wins
};

enum class IllegalMoveReason : uint8_t {
    None                 = 0,
    GameAlreadyOver      = 1,
    InvalidSquare        = 2,
    NoPieceOnSquare      = 3,
    WrongTurn            = 4,
    PieceCannotMoveThere = 5,
    KingInCheck          = 6,
    MissingPromotion     = 7
};

struct MoveResult {
    bool              success        = false;
    bool              needsPromotion = false;
    IllegalMoveReason reason         = IllegalMoveReason::None;
    std::string       message;
    std::string       san;
    Move              move;
};

class GameState {
public:
    GameState();

    void reset();
    bool loadFEN(const std::string& fen);

    // Attempts to play a move from -> to.
    // Pass promotionType = PieceType::None if not yet chosen; if a legal pawn promotion
    // exists from -> to, returns success=false, needsPromotion=true so the UI can prompt.
    MoveResult tryMove(int from, int to, PieceType promotionType = PieceType::None);
    MoveResult tryMoveAlgebraic(const std::string& fromSq, const std::string& toSq,
                                const std::string& promotionChar = "");

    bool undoLastMove();

    // Draw claims & resignations.
    bool canClaimThreefoldRepetition() const;
    bool canClaimFiftyMoveRule() const;
    bool canClaimDraw() const;
    std::string getClaimableDrawReason() const;

    bool claimDraw();
    bool acceptDrawAgreement();
    bool resign(Color resigningSide);

    // Queries for UI & tests.
    const Board& getBoard() const { return board_; }
    Board& getMutableBoard() { return board_; } // For future engine / Perft integration.

    Color getSideToMove() const { return board_.getSideToMove(); }
    bool isInCheck() const { return board_.isInCheck(board_.getSideToMove()); }
    int getCheckedKingSquare() const;
    bool isGameOver() const { return result_ != GameResult::Ongoing; }
    GameResult getResult() const { return result_; }
    std::string getStatusMessage() const;
    std::string getResultReason() const;

    std::vector<Move> getLegalMovesFrom(int fromSquare);
    const std::vector<UndoInfo>& getMoveHistory() const { return history_; }
    const std::vector<std::string>& getSanHistory() const { return sanHistory_; }
    const std::vector<Piece>& getCapturedByWhite() const { return capturedByWhite_; }
    const std::vector<Piece>& getCapturedByBlack() const { return capturedByBlack_; }
    int getRepetitionCount() const;

    // Last move info (INVALID_SQUARE if no moves played).
    int getLastMoveFrom() const;
    int getLastMoveTo() const;

    // Rule checks (public for unit testing).
    bool isInsufficientMaterial() const;
    bool isThreefoldRepetition() const;
    bool isFivefoldRepetition() const;
    bool isFiftyMoveRule() const;
    bool isSeventyFiveMoveRule() const;

private:
    Board board_;
    GameResult result_ = GameResult::Ongoing;
    std::vector<UndoInfo> history_;
    std::vector<std::string> sanHistory_;
    std::vector<uint64_t> repetitionHistory_;
    std::unordered_map<uint64_t, int> repetitionCounts_;
    std::vector<Piece> capturedByWhite_;
    std::vector<Piece> capturedByBlack_;

    void evaluateGameEndState();
    std::string buildSAN(const Move& move, const std::vector<Move>& allLegalMoves,
                         bool givesCheck, bool givesCheckmate) const;
    static PieceType parsePromotionType(const std::string& promo);
};

} // namespace chess

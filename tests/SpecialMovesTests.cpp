#include "TestFramework.h"
#include "GameState.h"
#include "Position.h"

using namespace chess;

TEST_CASE(CastlingKingsideAndQueenside) {
    GameState game;
    REQUIRE(game.loadFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"));

    // White castles kingside
    auto r1 = game.tryMoveAlgebraic("e1", "g1");
    REQUIRE(r1.success);
    REQUIRE_EQ(r1.san, std::string("O-O"));
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("g1")).type == PieceType::King);
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("f1")).type == PieceType::Rook);
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("h1")).isEmpty());

    // Black castles queenside
    auto r2 = game.tryMoveAlgebraic("e8", "c8");
    REQUIRE(r2.success);
    REQUIRE_EQ(r2.san, std::string("O-O-O"));
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("c8")).type == PieceType::King);
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("d8")).type == PieceType::Rook);
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("a8")).isEmpty());
}

TEST_CASE(CastlingBlockedByAttackOrCheck) {
    GameState game;
    // White king is in check from Black rook on e8 -> castling illegal
    REQUIRE(game.loadFEN("4r2k/8/8/8/8/8/8/R3K2R w KQ - 0 1"));
    auto rCheck = game.tryMoveAlgebraic("e1", "g1");
    REQUIRE(!rCheck.success);
    REQUIRE(rCheck.reason == IllegalMoveReason::KingInCheck);

    // f1 attacked by Black bishop on c4 -> kingside castling illegal, queenside legal
    REQUIRE(game.loadFEN("4k3/8/8/8/2b5/8/8/R3K2R w KQ - 0 1"));
    auto rThrough = game.tryMoveAlgebraic("e1", "g1");
    REQUIRE(!rThrough.success);
    auto rQueen = game.tryMoveAlgebraic("e1", "c1");
    REQUIRE(rQueen.success);
}

TEST_CASE(EnPassantAndHorizontalPinEdgeCase) {
    GameState game;
    REQUIRE(game.loadFEN("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1"));
    auto rEp = game.tryMoveAlgebraic("e5", "d6");
    REQUIRE(rEp.success);
    REQUIRE_EQ(rEp.san, std::string("exd6"));
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("d5")).isEmpty());
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("d6")).type == PieceType::Pawn);

    // Horizontal pin: White King on a5, White pawn on d5, Black pawn on e5, Black rook on h5.
    // Capturing en passant d5xe6 removes BOTH pawns from rank 5, exposing King on a5 to Rook on h5!
    REQUIRE(game.loadFEN("4k3/8/8/K2pP2r/8/8/8/8 b - - 0 1"));
    // Actually let's test after Black plays d7-d5:
    REQUIRE(game.loadFEN("4k3/3p4/8/K3P2r/8/8/8/8 b - - 0 1"));
    REQUIRE(game.tryMoveAlgebraic("d7", "d5").success);
    auto rPinnedEp = game.tryMoveAlgebraic("e5", "d6");
    REQUIRE(!rPinnedEp.success);
    REQUIRE(rPinnedEp.reason == IllegalMoveReason::KingInCheck);
}

TEST_CASE(PawnPromotionFlow) {
    GameState game;
    // Black king on e6 is checked when White promotes e7xd8=N+
    REQUIRE(game.loadFEN("3r4/4P3/4k3/8/8/8/8/4K3 w - - 0 1"));

    // Omitting promotion choice triggers needsPromotion
    auto rPrompt = game.tryMoveAlgebraic("e7", "d8");
    REQUIRE(!rPrompt.success);
    REQUIRE(rPrompt.needsPromotion);

    // Selecting Knight promotion
    auto rKnight = game.tryMoveAlgebraic("e7", "d8", "n");
    REQUIRE(rKnight.success);
    REQUIRE_EQ(rKnight.san, std::string("exd8=N+"));
    REQUIRE(game.getBoard().getPieceAt(Position::stringToSquare("d8")).type == PieceType::Knight);
}

TEST_CASE(CheckmateAndStalemate) {
    // Fool's mate
    GameState game;
    REQUIRE(game.tryMoveAlgebraic("f2", "f3").success);
    REQUIRE(game.tryMoveAlgebraic("e7", "e5").success);
    REQUIRE(game.tryMoveAlgebraic("g2", "g4").success);
    auto mate = game.tryMoveAlgebraic("d8", "h4");
    REQUIRE(mate.success);
    REQUIRE_EQ(mate.san, std::string("Qh4#"));
    REQUIRE(game.isGameOver());
    REQUIRE(game.getResult() == GameResult::CheckmateBlackWins);

    // Further moves are blocked
    auto blocked = game.tryMoveAlgebraic("e2", "e4");
    REQUIRE(!blocked.success);
    REQUIRE(blocked.reason == IllegalMoveReason::GameAlreadyOver);

    // Stalemate: Black king on h8, White queen on f7, White king on g5 -> White plays Qf7-g6? No, Qg6 is stalemate?
    // Wait: Kh8, WQf7, WKg6 -> Black has no moves and is not in check? Wait: f7 controls g7 & g8? No, f7 controls g8, g7, f8; g6 controls h7.
    // Let's use classic stalemate: Black king h8, White king f7, White queen g6 after moving from e6 -> g6.
    GameState stale;
    REQUIRE(stale.loadFEN("7k/5K2/4Q3/8/8/8/8/8 w - - 0 1"));
    auto rStale = stale.tryMoveAlgebraic("e6", "g6");
    REQUIRE(rStale.success);
    REQUIRE(stale.isGameOver());
    REQUIRE(stale.getResult() == GameResult::Stalemate);
}

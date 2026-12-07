#include "TestFramework.h"
#include "GameState.h"
#include "Position.h"

using namespace chess;

TEST_CASE(IllegalMoveDiagnostics) {
    GameState game;

    // Empty square
    auto rEmpty = game.tryMoveAlgebraic("e4", "e5");
    REQUIRE(!rEmpty.success);
    REQUIRE(rEmpty.reason == IllegalMoveReason::NoPieceOnSquare);

    // Wrong turn
    auto rWrongTurn = game.tryMoveAlgebraic("e7", "e5");
    REQUIRE(!rWrongTurn.success);
    REQUIRE(rWrongTurn.reason == IllegalMoveReason::WrongTurn);

    // Invalid piece movement
    auto rBadMove = game.tryMoveAlgebraic("e2", "e5");
    REQUIRE(!rBadMove.success);
    REQUIRE(rBadMove.reason == IllegalMoveReason::PieceCannotMoveThere);

    // Move leaving king in check (pinned piece)
    REQUIRE(game.loadFEN("4k3/8/8/8/4r3/8/4R3/4K3 w - - 0 1"));
    auto rPinned = game.tryMoveAlgebraic("e2", "d2");
    REQUIRE(!rPinned.success);
    REQUIRE(rPinned.reason == IllegalMoveReason::KingInCheck);
}

TEST_CASE(ThreefoldRepetitionAndClaim) {
    GameState game;
    auto repeatCycle = [&]() {
        REQUIRE(game.tryMoveAlgebraic("g1", "f3").success);
        REQUIRE(game.tryMoveAlgebraic("g8", "f6").success);
        REQUIRE(game.tryMoveAlgebraic("f3", "g1").success);
        REQUIRE(game.tryMoveAlgebraic("f6", "g8").success);
    };

    repeatCycle(); // 2nd occurrence of initial position
    REQUIRE(!game.canClaimThreefoldRepetition());

    repeatCycle(); // 3rd occurrence
    REQUIRE(game.canClaimThreefoldRepetition());
    REQUIRE(!game.isGameOver()); // Claimable draw, not auto-ended until claimed or 5-fold

    REQUIRE(game.claimDraw());
    REQUIRE(game.isGameOver());
    REQUIRE(game.getResult() == GameResult::DrawThreefoldRepetition);
}

TEST_CASE(FiftyMoveRuleAndReset) {
    GameState game;
    REQUIRE(game.loadFEN("4k3/8/8/8/8/8/8/R3K2R w - - 99 50"));
    REQUIRE(!game.canClaimFiftyMoveRule());

    REQUIRE(game.tryMoveAlgebraic("a1", "a2").success);
    REQUIRE_EQ(game.getBoard().getHalfmoveClock(), 100);
    REQUIRE(game.canClaimFiftyMoveRule());
    REQUIRE(game.claimDraw());
    REQUIRE(game.getResult() == GameResult::DrawFiftyMoveRule);
}

TEST_CASE(InsufficientMaterialChecks) {
    GameState game;
    REQUIRE(game.loadFEN("4k3/8/8/8/8/8/8/4K3 w - - 0 1")); // K vs K
    REQUIRE(game.getResult() == GameResult::DrawInsufficientMaterial);

    REQUIRE(game.loadFEN("4k3/8/8/8/8/8/2B5/4K3 w - - 0 1")); // K+B vs K
    REQUIRE(game.getResult() == GameResult::DrawInsufficientMaterial);

    REQUIRE(game.loadFEN("4k3/8/8/8/8/8/2N5/4K3 w - - 0 1")); // K+N vs K
    REQUIRE(game.getResult() == GameResult::DrawInsufficientMaterial);

    // K+B vs K+B on same square color (c1 = dark, f8 = dark -> c1=2+0=2 even, f8=5+7=12 even)
    REQUIRE(game.loadFEN("4kb2/8/8/8/8/8/8/2B1K3 w - - 0 1"));
    REQUIRE(game.getResult() == GameResult::DrawInsufficientMaterial);

    // K+B vs K+B on opposite square colors (c1 = dark, c8 = light -> c8=2+7=9 odd) -> NOT insufficient
    REQUIRE(game.loadFEN("2b1k3/8/8/8/8/8/8/2B1K3 w - - 0 1"));
    REQUIRE(game.getResult() == GameResult::Ongoing);
}

TEST_CASE(UndoRestoresCompleteState) {
    GameState game;
    REQUIRE(game.tryMoveAlgebraic("e2", "e4").success);
    REQUIRE(game.tryMoveAlgebraic("d7", "d5").success);
    REQUIRE(game.tryMoveAlgebraic("e4", "d5").success);

    REQUIRE_EQ(game.getCapturedByWhite().size(), size_t{1});
    REQUIRE_EQ(game.getSanHistory().size(), size_t{3});

    REQUIRE(game.undoLastMove());
    REQUIRE_EQ(game.getCapturedByWhite().size(), size_t{0});
    REQUIRE_EQ(game.getSanHistory().size(), size_t{2});
    REQUIRE_EQ(game.getBoard().getEnPassantSquare(), Position::stringToSquare("d6"));

    REQUIRE(game.undoLastMove());
    REQUIRE(game.undoLastMove());
    REQUIRE_EQ(game.getBoard().toFEN(), std::string(Board::STARTING_FEN));
    REQUIRE(!game.undoLastMove());
}

TEST_CASE(SanDisambiguationAndResign) {
    GameState game;
    // Two knights on b1 and f3 can both move to d2 -> "Nbd2"
    REQUIRE(game.loadFEN("4k3/8/8/8/8/5N2/8/1N2K3 w - - 0 1"));
    auto rFile = game.tryMoveAlgebraic("b1", "d2");
    REQUIRE(rFile.success);
    REQUIRE_EQ(rFile.san, std::string("Nbd2"));

    // Two rooks on a1 and a5 can both move to a3 -> "R1a3"
    REQUIRE(game.loadFEN("4k3/8/8/R7/8/8/8/R3K3 w - - 0 1"));
    auto rRank = game.tryMoveAlgebraic("a1", "a3");
    REQUIRE(rRank.success);
    REQUIRE_EQ(rRank.san, std::string("R1a3"));

    REQUIRE(game.resign(Color::Black));
    REQUIRE(game.isGameOver());
    REQUIRE(game.getResult() == GameResult::ResignedBlack);
}

#include "TestFramework.h"
#include "Board.h"
#include "MoveGenerator.h"
#include "Position.h"
#include <iostream>

using namespace chess;

TEST_CASE(InitialPositionAndFenRoundTrip) {
    Board board;
    REQUIRE_EQ(board.toFEN(), std::string(Board::STARTING_FEN));
    REQUIRE(board.getSideToMove() == Color::White);
    REQUIRE_EQ(board.getCastlingRights(), static_cast<uint8_t>(CASTLE_ALL));
    REQUIRE_EQ(board.getEnPassantSquare(), INVALID_SQUARE);
    REQUIRE(!board.isInCheck(Color::White));
    REQUIRE(!board.isInCheck(Color::Black));
}

TEST_CASE(PerftStartingPositionDepth1To4) {
    Board board;
    REQUIRE_EQ(MoveGenerator::perft(board, 1), 20ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 2), 400ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 3), 8902ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 4), 197281ULL);
    // Ensure Perft restored board cleanly
    REQUIRE_EQ(board.toFEN(), std::string(Board::STARTING_FEN));
}

TEST_CASE(PerftKiwipetePosition) {
    // Classic Perft stress position testing castling, promotions, pins, and captures
    Board board;
    REQUIRE(board.loadFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"));
    REQUIRE_EQ(MoveGenerator::perft(board, 1), 48ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 2), 2039ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 3), 97862ULL);
}

TEST_CASE(PerftEnPassantAndRookPinPosition) {
    // Standard Perft Position 3: tests en passant, discovered checks, promotions
    Board board;
    REQUIRE(board.loadFEN("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"));
    REQUIRE_EQ(MoveGenerator::perft(board, 1), 14ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 2), 191ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 3), 2812ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 4), 43238ULL);
}

TEST_CASE(PerftPromotionAndCastlingPosition) {
    // Standard Perft Position 5 (Edwards): promotions + castling + checks
    Board board;
    REQUIRE(board.loadFEN("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8"));
    REQUIRE_EQ(MoveGenerator::perft(board, 1), 44ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 2), 1486ULL);
    REQUIRE_EQ(MoveGenerator::perft(board, 3), 62379ULL);
}

TEST_CASE(IndividualPieceMovementsAndPins) {
    // Pinned knight on c3 cannot move when Black bishop on b4 pins it to White king on e1?
    // Wait: a4-e1 isn't a diagonal; a5-e1 is! Bishop on a5 pins knight on c3 to king on e1.
    Board board;
    REQUIRE(board.loadFEN("4k3/8/8/b7/8/2N5/8/4K3 w - - 0 1"));
    std::vector<Move> knightMoves;
    MoveGenerator::generateLegalMovesFrom(board, Position::stringToSquare("c3"), knightMoves);
    REQUIRE_EQ(knightMoves.size(), size_t{0});

    // Bishop on d2 pinned along d-file by Rook on d8 to King on d1 has 0 legal moves
    REQUIRE(board.loadFEN("3rk3/8/8/8/8/8/3B4/3K4 w - - 0 1"));
    std::vector<Move> bishopMoves;
    MoveGenerator::generateLegalMovesFrom(board, Position::stringToSquare("d2"), bishopMoves);
    REQUIRE_EQ(bishopMoves.size(), size_t{0});

    // Rook on d2 pinned along d-file CAN move along the d-file (d3..d8)
    REQUIRE(board.loadFEN("3rk3/8/8/8/8/8/3R4/3K4 w - - 0 1"));
    std::vector<Move> rookMoves;
    MoveGenerator::generateLegalMovesFrom(board, Position::stringToSquare("d2"), rookMoves);
    REQUIRE_EQ(rookMoves.size(), size_t{6});
}

int main() {
    int passed = 0;
    int failed = 0;
    for (const auto& tc : testfw::registry()) {
        try {
            tc.fn();
            std::cout << "[PASS] " << tc.name << "\n";
            ++passed;
        } catch (const std::exception& ex) {
            std::cerr << "[FAIL] " << tc.name << ": " << ex.what() << "\n";
            ++failed;
        }
    }
    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}

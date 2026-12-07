#include "GameState.h"
#include "MoveGenerator.h"
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include <string>
#include <vector>

using namespace chess;
using emscripten::val;

namespace {

std::string pieceToCode(const Piece& p) {
    if (p.isEmpty()) return "";
    std::string code;
    code.push_back(p.color == Color::White ? 'w' : 'b');
    code += Piece::typeToShortName(p.type);
    return code;
}

PieceType promoFromString(const std::string& promo) {
    if (promo.empty()) return PieceType::None;
    switch (promo[0]) {
        case 'q': case 'Q': return PieceType::Queen;
        case 'r': case 'R': return PieceType::Rook;
        case 'b': case 'B': return PieceType::Bishop;
        case 'n': case 'N': return PieceType::Knight;
        default: return PieceType::None;
    }
}

} // namespace

class ChessWasmBridge {
public:
    ChessWasmBridge() = default;

    void reset() {
        game_.reset();
    }

    bool loadFEN(const std::string& fen) {
        return game_.loadFEN(fen);
    }

    std::string getFEN() const {
        return game_.getBoard().toFEN();
    }

    val getSnapshot() const {
        val obj = val::object();

        // 64-square board array (0 = a1 .. 63 = h8)
        val boardArr = val::array();
        const Board& b = game_.getBoard();
        for (int sq = 0; sq < NUM_SQUARES; ++sq) {
            boardArr.set(sq, pieceToCode(b.getPieceAt(sq)));
        }
        obj.set("board", boardArr);

        obj.set("turn", b.getSideToMove() == Color::White ? std::string("w") : std::string("b"));
        obj.set("inCheck", game_.isInCheck());
        obj.set("checkedKingSquare", game_.getCheckedKingSquare());
        obj.set("isGameOver", game_.isGameOver());
        obj.set("result", static_cast<int>(game_.getResult()));
        obj.set("statusMessage", game_.getStatusMessage());
        obj.set("resultReason", game_.getResultReason());
        obj.set("canClaimDraw", game_.canClaimDraw());
        obj.set("claimableDrawReason", game_.getClaimableDrawReason());
        obj.set("lastMoveFrom", game_.getLastMoveFrom());
        obj.set("lastMoveTo", game_.getLastMoveTo());
        obj.set("halfmoveClock", b.getHalfmoveClock());
        obj.set("fullmoveNumber", b.getFullmoveNumber());

        val historyArr = val::array();
        const auto& sans = game_.getSanHistory();
        for (size_t i = 0; i < sans.size(); ++i) {
            historyArr.set(i, sans[i]);
        }
        obj.set("moveHistory", historyArr);

        val capW = val::array();
        const auto& cw = game_.getCapturedByWhite();
        for (size_t i = 0; i < cw.size(); ++i) {
            capW.set(i, pieceToCode(cw[i]));
        }
        obj.set("capturedByWhite", capW);

        val capB = val::array();
        const auto& cb = game_.getCapturedByBlack();
        for (size_t i = 0; i < cb.size(); ++i) {
            capB.set(i, pieceToCode(cb[i]));
        }
        obj.set("capturedByBlack", capB);

        return obj;
    }

    val getLegalMovesFrom(int fromSquare) {
        val arr = val::array();
        std::vector<Move> moves = game_.getLegalMovesFrom(fromSquare);
        for (size_t i = 0; i < moves.size(); ++i) {
            const Move& m = moves[i];
            val item = val::object();
            item.set("from", m.from);
            item.set("to", m.to);
            item.set("isCapture", m.isCapture());
            item.set("isPromotion", m.isPromotion());
            item.set("isCastle", m.isCastle());
            item.set("isEnPassant", m.isEnPassant());
            item.set("promotion", m.isPromotion() ? std::string(Piece::typeToShortName(m.promotionType)) : std::string(""));
            arr.set(i, item);
        }
        return arr;
    }

    val tryMove(int fromSquare, int toSquare, const std::string& promotion) {
        MoveResult r = game_.tryMove(fromSquare, toSquare, promoFromString(promotion));
        val obj = val::object();
        obj.set("success", r.success);
        obj.set("needsPromotion", r.needsPromotion);
        obj.set("reason", static_cast<int>(r.reason));
        obj.set("message", r.message);
        obj.set("san", r.san);
        return obj;
    }

    bool undoMove() {
        return game_.undoLastMove();
    }

    bool claimDraw() {
        return game_.claimDraw();
    }

    bool acceptDraw() {
        return game_.acceptDrawAgreement();
    }

    bool resign(const std::string& side) {
        if (side == "w" || side == "W") return game_.resign(Color::White);
        if (side == "b" || side == "B") return game_.resign(Color::Black);
        return false;
    }

    double perft(int depth) {
        Board copy = game_.getBoard();
        return static_cast<double>(MoveGenerator::perft(copy, depth));
    }

private:
    GameState game_;
};

EMSCRIPTEN_BINDINGS(chess_core_module) {
    emscripten::class_<ChessWasmBridge>("ChessGame")
        .constructor<>()
        .function("reset", &ChessWasmBridge::reset)
        .function("loadFEN", &ChessWasmBridge::loadFEN)
        .function("getFEN", &ChessWasmBridge::getFEN)
        .function("getSnapshot", &ChessWasmBridge::getSnapshot)
        .function("getLegalMovesFrom", &ChessWasmBridge::getLegalMovesFrom)
        .function("tryMove", &ChessWasmBridge::tryMove)
        .function("undoMove", &ChessWasmBridge::undoMove)
        .function("claimDraw", &ChessWasmBridge::claimDraw)
        .function("acceptDraw", &ChessWasmBridge::acceptDraw)
        .function("resign", &ChessWasmBridge::resign)
        .function("perft", &ChessWasmBridge::perft);
}

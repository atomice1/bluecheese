/*
 * bluecheese
 * Copyright (C) 2022-2023 Chris January
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <QTest>

#include "chessboard.h"

using namespace Chessboard;

class TestBoardState : public QObject
{
    Q_OBJECT
private:
    static int countPositions(const BoardState& state, int depth)
    {
        int count = 0;
        const auto moves = state.legalMoves();
        for (const auto& move : moves) {
            BoardState next = state;
            bool promotionRequired = false;
            next.move(move.first, move.second, &promotionRequired);
            if (!promotionRequired) {
                count += (depth == 1) ? 1 : countPositions(next, depth - 1);
                continue;
            }
            for (Piece piece : { Piece::Queen, Piece::Rook, Piece::Bishop, Piece::Knight }) {
                BoardState promoted = next;
                promoted.promote(piece);
                count += (depth == 1) ? 1 : countPositions(promoted, depth - 1);
            }
        }
        return count;
    }

private slots:
    void fenRecordRoundTrip()
    {
        BoardState state = BoardState::newGame();
        const QString record = state.toFenString();
        const BoardState state2 = BoardState::fromFenString(record);
        const QString record2 = state2.toFenString();
        QCOMPARE(record2, record);
    }

    void initialBoardFenRecord()
    {
        BoardState state = BoardState::newGame();
        const QString expected = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
        const QString actual = state.toFenString();
        QCOMPARE(actual, expected);
    }

    void fenRecordAfterMoves()
    {
        BoardState state = BoardState::newGame();
        state.move(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("e4"));
        const QString expected1 = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
        const QString actual1 = state.toFenString();
        QCOMPARE(actual1, expected1);
        state.move(Square::fromAlgebraicString("c7"), Square::fromAlgebraicString("c5"));
        const QString expected2 = "rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq c6 0 2";
        const QString actual2 = state.toFenString();
        QCOMPARE(actual2, expected2);
        state.move(Square::fromAlgebraicString("g1"), Square::fromAlgebraicString("f3"));
        const QString expected3 = "rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2";
        const QString actual3 = state.toFenString();
        QCOMPARE(actual3, expected3);
    }

    void castlingRights()
    {
        const QString whiteInitialState = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQkq - 0 1";
        BoardState state = BoardState::fromFenString(whiteInitialState);
        QVERIFY(state.isValid());
        const QString actual1 = state.toFenString();
        QCOMPARE(actual1, whiteInitialState);
        // Move white kingside rook; check white kingside castling is no longer available.
        state.move(Square::fromAlgebraicString("h1"), Square::fromAlgebraicString("g1"));
        const QString expected2 = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K1R1 b Qkq - 1 1";
        const QString actual2 = state.toFenString();
        QCOMPARE(actual2, expected2);
        // Move white queenside rook; check white queenside castling is no longer available.
        state = BoardState::fromFenString(whiteInitialState);
        state.move(Square::fromAlgebraicString("a1"), Square::fromAlgebraicString("b1"));
        const QString expected3 = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/1R2K2R b Kkq - 1 1";
        const QString actual3 = state.toFenString();
        QCOMPARE(actual3, expected3);
        // Move white king; check both white castlings are no longer vailable.
        state = BoardState::fromFenString(whiteInitialState);
        state.move(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("d1"));
        const QString expected4 = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R2K3R b kq - 1 1";
        const QString actual4 = state.toFenString();
        QCOMPARE(actual4, expected4);

        const QString blackInitialState = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R b KQkq - 0 1";
        state = BoardState::fromFenString(blackInitialState);
        QVERIFY(state.isValid());
        const QString actual5 = state.toFenString();
        QCOMPARE(actual5, blackInitialState);
        // Move black kingside rook; check black kingside castling is no longer available.
        state.move(Square::fromAlgebraicString("h8"), Square::fromAlgebraicString("g8"));
        const QString expected6 = "r3k1r1/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQq - 1 2";
        const QString actual6 = state.toFenString();
        QCOMPARE(actual6, expected6);
        // Move black queenside rook; check black queenside castling is no longer available.
        state = BoardState::fromFenString(blackInitialState);
        state.move(Square::fromAlgebraicString("a8"), Square::fromAlgebraicString("b8"));
        const QString expected7 = "1r2k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQk - 1 2";
        const QString actual7 = state.toFenString();
        QCOMPARE(actual7, expected7);
        // Move black king; check both black castlings are no longer vailable.
        state = BoardState::fromFenString(blackInitialState);
        state.move(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("d8"));
        const QString expected8 = "r2k3r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQ - 1 2";
        const QString actual8 = state.toFenString();
        QCOMPARE(actual8, expected8);
    }

    void legalMovePawn()
    {
        BoardState state = BoardState::newGame();
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("e4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("e3")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("f7"), Square::fromAlgebraicString("f6")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("f7"), Square::fromAlgebraicString("f5")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("e5")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("f3")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("d3")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("a1")));
        state.move(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("e4"));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("f7"), Square::fromAlgebraicString("f6")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("f7"), Square::fromAlgebraicString("f5")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("f7"), Square::fromAlgebraicString("e3")));
        state.move(Square::fromAlgebraicString("f7"), Square::fromAlgebraicString("f5"));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e4"), Square::fromAlgebraicString("e5")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e4"), Square::fromAlgebraicString("f5")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e4"), Square::fromAlgebraicString("d5")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e4"), Square::fromAlgebraicString("e6")));
        state.move(Square::fromAlgebraicString("e4"), Square::fromAlgebraicString("f5"));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("g7"), Square::fromAlgebraicString("g5")));
        state.move(Square::fromAlgebraicString("g7"), Square::fromAlgebraicString("g5"));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("f5"), Square::fromAlgebraicString("f6")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("f5"), Square::fromAlgebraicString("g6"))); // en passant capture
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("f5"), Square::fromAlgebraicString("e6")));
        state.move(Square::fromAlgebraicString("f5"), Square::fromAlgebraicString("g6"));
        const QString expected = "rnbqkbnr/ppppp2p/6P1/8/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 3";
        const QString actual = state.toFenString();
        QCOMPARE(actual, expected);
        state.move(Square::fromAlgebraicString("a2"), Square::fromAlgebraicString("a4"));
        state.move(Square::fromAlgebraicString("a7"), Square::fromAlgebraicString("a5"));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("a4"), Square::fromAlgebraicString("a5")));
    }

    void legalMoveQueen()
    {
        BoardState state = BoardState::newGame();
        state[Square::fromAlgebraicString("d1")] = ColouredPiece::None;
        state[Square::fromAlgebraicString("d4")] = ColouredPiece(Colour::White, Piece::Queen);

        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("d3")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("d5")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("d6")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("a4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("b4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("c4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("e4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("f4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("g4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("h4")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("c3")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("c5")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("b6")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("e5")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("f6")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("e3")));

        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("d7")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("a7")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("g7")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("h8")));

        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("d2")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("d1")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("b2")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("a1")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("f2")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("d4"), Square::fromAlgebraicString("g1")));
    }

    void checkmate()
    {
        BoardState state = BoardState::newGame();
        QVERIFY(!state.isCheckmate());
        state = BoardState::fromFenString("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
        QVERIFY(state.isValid());
        QVERIFY(!state.isCheck());
        QVERIFY(!state.isCheckmate());
        state = BoardState::fromFenString("rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq c6 0 2");
        QVERIFY(state.isValid());
        QVERIFY(!state.isCheck());
        QVERIFY(!state.isCheckmate());
        state = BoardState::fromFenString("rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");
        QVERIFY(state.isValid());
        QVERIFY(!state.isCheck());
        QVERIFY(!state.isCheckmate());

        state = BoardState::fromFenString("3b1q1q/1N2PRQ1/rR3KBr/B4PP1/2Pk1r1b/1P2P1N1/2P2P2/8 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("R5k1/5ppp/8/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("8/4Nppk/8/7R/8/8/8/6K1 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6kR/6P1/5K2/8/8/8/8/8 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("7k/7R/5N2/8/8/8/8/6K1 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("5rk1/7B/8/4B1N1/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("2kr4/3n4/B7/4B3/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("5qk1/6pQ/6P1/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("7k/5N1p/8/6R1/8/8/8/6K1 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("8/8/8/8/6p1/5qk1/7Q/6K1 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6k1/6Q1/5B2/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("8/8/6qp/6pk/6P1/5P2/5B2/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("7k/7p/8/3B4/3B4/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6q1/6kp/5Q2/6P1/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("3rkr2/8/4Q3/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("7k/6p1/8/7Q/2B5/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("4R3/4kp2/5N2/4P3/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6kR/5p2/5B2/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("3q1b2/4kB2/3p4/3NN3/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6k1/5pQ1/5Pp1/8/8/8/8/6K1 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6Q1/5Bpk/7p/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6k1/6pp/6N1/3B4/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("7k/7p/8/4B1R1/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("1nbB4/1pk5/2p5/8/8/8/8/3RK3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("3Rk3/5p2/5B2/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("5rk1/5p1p/8/8/8/8/1B6/4K1R1 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6k1/6Q1/5P2/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("6rk/5Npp/8/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("5rk1/4Np1p/5B2/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("3r1r2/4k3/4Q3/3B4/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("7k/8/8/6R1/7Q/8/8/7K b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
        state = BoardState::fromFenString("5Q1k/7p/8/8/8/8/8/4K3 b - -");
        QVERIFY(state.isValid());
        QVERIFY(state.isCheckmate());
    }

    void check()
    {
        BoardState state = BoardState::newGame();
        QVERIFY(!state.isCheckmate());
        QVERIFY(!state.isCheck());
        state = BoardState::fromFenString("qrb5/rk1p1K2/p2P4/Pp6/1N2B3/6p1/5n2/6b1 b - - 0 1");
        QVERIFY(!state.isCheckmate());
        QVERIFY(state.isCheck());
    }

    void canCastle()
    {
        const QString whiteInitialState = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQkq - 0 1";
        BoardState state = BoardState::fromFenString(whiteInitialState);
        QVERIFY(state.isValid());
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("g1")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("h1")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("b1")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("a1")));
        state.activeColour = Colour::Black;
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("h8")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("b8")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("a8")));
        state.activeColour = Colour::White;
        state.whiteKingsideCastlingAvailable = false;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("g1")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        state = BoardState::fromFenString(whiteInitialState);
        state.whiteQueensideCastlingAvailable = false;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        state.blackKingsideCastlingAvailable = false;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        QVERIFY(state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        state.blackQueensideCastlingAvailable = false;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
        state = BoardState::fromFenString(whiteInitialState);
        state[Square::fromAlgebraicString("g2")] = ColouredPiece::None;
        state[Square::fromAlgebraicString("g4")] = ColouredPiece(Colour::Black, Piece::Rook);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("g1")));
        state = BoardState::fromFenString(whiteInitialState);
        state[Square::fromAlgebraicString("d2")] = ColouredPiece::None;
        state[Square::fromAlgebraicString("d4")] = ColouredPiece(Colour::Black, Piece::Rook);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        state[Square::fromAlgebraicString("g7")] = ColouredPiece::None;
        state[Square::fromAlgebraicString("g5")] = ColouredPiece(Colour::White, Piece::Rook);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        state[Square::fromAlgebraicString("d7")] = ColouredPiece::None;
        state[Square::fromAlgebraicString("d5")] = ColouredPiece(Colour::White, Piece::Rook);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::White;
        state[Square::fromAlgebraicString("g1")] = ColouredPiece(Colour::White, Piece::Bishop);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("g1")));
        state[Square::fromAlgebraicString("b1")] = ColouredPiece(Colour::White, Piece::Bishop);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        state.activeColour = Colour::Black;
        state[Square::fromAlgebraicString("g7")] = ColouredPiece(Colour::White, Piece::Bishop);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        state[Square::fromAlgebraicString("b7")] = ColouredPiece(Colour::White, Piece::Bishop);
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
        // missing rook
        state = BoardState::fromFenString(whiteInitialState);
        state[Square::fromAlgebraicString("h1")] = ColouredPiece::None;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("g1")));
        state = BoardState::fromFenString(whiteInitialState);
        state[Square::fromAlgebraicString("a1")] = ColouredPiece::None;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        state[Square::fromAlgebraicString("h8")] = ColouredPiece::None;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        state[Square::fromAlgebraicString("a8")] = ColouredPiece::None;
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
    }

    void castling()
    {
        const QString whiteInitialState = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQkq - 0 1";
        BoardState state = BoardState::fromFenString(whiteInitialState);
        QVERIFY(state.isValid());
        QVERIFY(state.move(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("g1")));
        QVERIFY(state[Square::fromAlgebraicString("g1")] == ColouredPiece(Colour::White, Piece::King));
        QVERIFY(state[Square::fromAlgebraicString("f1")] == ColouredPiece(Colour::White, Piece::Rook));
        state = BoardState::fromFenString(whiteInitialState);
        QVERIFY(state.move(Square::fromAlgebraicString("e1"), Square::fromAlgebraicString("c1")));
        QVERIFY(state[Square::fromAlgebraicString("c1")] == ColouredPiece(Colour::White, Piece::King));
        QVERIFY(state[Square::fromAlgebraicString("d1")] == ColouredPiece(Colour::White, Piece::Rook));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        QVERIFY(state.move(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        QVERIFY(state[Square::fromAlgebraicString("g8")] == ColouredPiece(Colour::Black, Piece::King));
        QVERIFY(state[Square::fromAlgebraicString("f8")] == ColouredPiece(Colour::Black, Piece::Rook));
        state = BoardState::fromFenString(whiteInitialState);
        state.activeColour = Colour::Black;
        QVERIFY(state.move(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
        QVERIFY(state[Square::fromAlgebraicString("c8")] == ColouredPiece(Colour::Black, Piece::King));
        QVERIFY(state[Square::fromAlgebraicString("d8")] == ColouredPiece(Colour::Black, Piece::Rook));
    }

    void cannotCastleInCheck()
    {
        const Square e1 = Square::fromAlgebraicString("e1");
        const Square g1 = Square::fromAlgebraicString("g1");
        const Square c1 = Square::fromAlgebraicString("c1");
        BoardState state = BoardState::fromFenString("4k3/4r3/8/8/8/8/8/R3K2R w KQ - 0 1");
        QVERIFY(state.isCheck());
        QVERIFY(!state.isLegalMove(e1, g1));
        QVERIFY(!state.isLegalMove(e1, c1));
        // The same for black.
        state = BoardState::fromFenString("r3k2r/8/8/8/8/8/4R3/4K3 b kq - 0 1");
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("g8")));
        QVERIFY(!state.isLegalMove(Square::fromAlgebraicString("e8"), Square::fromAlgebraicString("c8")));
    }

    void cannotCastleThroughPawnAttack()
    {
        const Square e1 = Square::fromAlgebraicString("e1");
        const Square g1 = Square::fromAlgebraicString("g1");
        const Square c1 = Square::fromAlgebraicString("c1");
        // The pawn attacks f1 and h1.
        BoardState state = BoardState::fromFenString("4k3/8/8/8/8/8/6p1/R3K2R w KQ - 0 1");
        QVERIFY(!state.isLegalMove(e1, g1));
        QVERIFY(state.isLegalMove(e1, c1));
        // The pawn attacks a1 and c1.
        state = BoardState::fromFenString("4k3/8/8/8/8/8/1p6/R3K2R w KQ - 0 1");
        QVERIFY(state.isLegalMove(e1, g1));
        QVERIFY(!state.isLegalMove(e1, c1));
        // Only the rook passes through b1, so it may be attacked.
        state = BoardState::fromFenString("1r2k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
        QVERIFY(state.isLegalMove(e1, c1));
    }

    void capturedRookCannotCastle()
    {
        BoardState state = BoardState::fromFenString("4k3/8/8/8/8/6n1/8/R3K2R b KQ - 0 1");
        QVERIFY(state.move(Square::fromAlgebraicString("g3"), Square::fromAlgebraicString("h1")));
        QVERIFY(!state.whiteKingsideCastlingAvailable);
        QVERIFY(state.whiteQueensideCastlingAvailable);
        state = BoardState::fromFenString("r3k2r/8/1N6/8/8/8/8/4K3 w kq - 0 1");
        QVERIFY(state.move(Square::fromAlgebraicString("b6"), Square::fromAlgebraicString("a8")));
        QVERIFY(state.blackKingsideCastlingAvailable);
        QVERIFY(!state.blackQueensideCastlingAvailable);
    }

    void enPassantCheck()
    {
        const Square e5 = Square::fromAlgebraicString("e5");
        const Square d6 = Square::fromAlgebraicString("d6");
        // Both pawns leave the row, which exposes the king to the rook.
        BoardState state = BoardState::fromFenString("4k3/8/8/K2pP2r/8/8/8/8 w - d6 0 1");
        QVERIFY(!state.isLegalMove(e5, d6));
        state = BoardState::fromFenString("4k3/8/8/K2pP3/8/8/8/8 w - d6 0 1");
        QVERIFY(state.isLegalMove(e5, d6));
        // Capturing the pawn that gives check is allowed.
        state = BoardState::fromFenString("4k3/8/8/3pP3/2K5/8/8/8 w - d6 0 1");
        QVERIFY(state.isCheck());
        QVERIFY(state.isLegalMove(e5, d6));
    }

    void perft_data()
    {
        // https://www.chessprogramming.org/Perft_Results
        QTest::addColumn<QString>("fen");
        QTest::addColumn<QList<int> >("counts");
        QTest::newRow("new game") << "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" << QList<int> { 20, 400, 8902 };
        QTest::newRow("castling") << "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" << QList<int> { 48, 2039, 97862 };
        QTest::newRow("en passant") << "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1" << QList<int> { 14, 191, 2812, 43238 };
        QTest::newRow("promotion") << "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1" << QList<int> { 6, 264, 9467 };
    }

    //! Checks the number of positions after each number of moves.
    void perft()
    {
        QFETCH(QString, fen);
        QFETCH(QList<int>, counts);
        const BoardState state = BoardState::fromFenString(fen);
        for (int i=0;i<counts.size();++i)
            QCOMPARE(countPositions(state, i + 1), counts[i]);
    }

    void promotion()
    {
        const QString whiteInitialState = "4k3/Pppppppp/8/8/8/8/1PPPPPPP/4K3 w KQkq - 0 1";
        BoardState state = BoardState::fromFenString(whiteInitialState);
        bool promotion = false;
        QVERIFY(state.move(Square::fromAlgebraicString("h2"), Square::fromAlgebraicString("h4"), &promotion));
        QVERIFY(!promotion);
        state = BoardState::fromFenString(whiteInitialState);
        promotion = false;
        QVERIFY(state.move(Square::fromAlgebraicString("a7"), Square::fromAlgebraicString("a8"), &promotion));
        QVERIFY(promotion);
        QVERIFY(state.activeColour == Colour::White);
        QVERIFY(state.promote(Piece::Queen));
        QVERIFY(state[Square::fromAlgebraicString("a8")] == ColouredPiece(Colour::White, Piece::Queen));
        QVERIFY(state.activeColour == Colour::Black);

        const QString blackInitialState = "4k3/ppppppp1/8/8/8/8/PPPPPPPp/4K3 b KQkq - 0 1";
        state = BoardState::fromFenString(blackInitialState);
        promotion = false;
        QVERIFY(state.move(Square::fromAlgebraicString("a7"), Square::fromAlgebraicString("a5"), &promotion));
        QVERIFY(!promotion);
        state = BoardState::fromFenString(blackInitialState);
        promotion = false;
        QVERIFY(state.move(Square::fromAlgebraicString("h2"), Square::fromAlgebraicString("h1"), &promotion));
        QVERIFY(promotion);
        QVERIFY(state.activeColour == Colour::Black);
        QVERIFY(state.promote(Piece::Queen));
        QVERIFY(state[Square::fromAlgebraicString("h1")] == ColouredPiece(Colour::Black, Piece::Queen));
        QVERIFY(state.activeColour == Colour::White);
    }

    void isLegal()
    {
        BoardState state = BoardState::newGame();
        IllegalBoardReason reason;
        bool legal = state.isLegal(&reason);
        QVERIFY(legal);
        state = BoardState();
        legal = state.isLegal(&reason);
        QVERIFY(!legal);
        QVERIFY(reason == IllegalBoardReason::NoBlackKing || reason == IllegalBoardReason::NoWhiteKing);
    }

    void algebraicNotationMove()
    {
        BoardState state = BoardState::newGame();
        QVERIFY(state.move("f3"));
        QCOMPARE(state[Square::fromAlgebraicString("f2")], ColouredPiece::None);
        QCOMPARE(state[Square::fromAlgebraicString("f3")], ColouredPiece::WhitePawn);
        QVERIFY(state.move("e6"));
        QCOMPARE(state[Square::fromAlgebraicString("e7")], ColouredPiece::None);
        QCOMPARE(state[Square::fromAlgebraicString("e6")], ColouredPiece::BlackPawn);
        QVERIFY(state.move("g4"));
        QCOMPARE(state[Square::fromAlgebraicString("g2")], ColouredPiece::None);
        QCOMPARE(state[Square::fromAlgebraicString("g4")], ColouredPiece::WhitePawn);
        QVERIFY(state.move("Qh4#"));
        QCOMPARE(state[Square::fromAlgebraicString("d8")], ColouredPiece::None);
        QCOMPARE(state[Square::fromAlgebraicString("h4")], ColouredPiece::BlackQueen);
        QVERIFY(state.isCheckmate());
    }

    void stalemate()
    {
        BoardState state = BoardState::fromFenString("k1K5/8/8/8/8/8/8/1Q6 w - - 0 1");
        QVERIFY(state.move("Qb6"));
        QVERIFY(!state.isCheckmate());
        DrawReason reason;
        QVERIFY(state.isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::Stalemate);
    }

    void threeFoldRepetitionRule()
    {
        BoardState state = BoardState::newGame();
        QVERIFY(state.move("Nf3"));
        QVERIFY(state.move("Nf6"));
        QVERIFY(state.move("Ng1"));
        QVERIFY(state.move("Ng8"));
        QVERIFY(state.move("Nf3"));
        QVERIFY(state.move("Nf6"));
        QVERIFY(state.move("Ng1"));
        QVERIFY(state.move("Ng8"));
        DrawReason reason;
        QVERIFY(state.isClaimableDraw(&reason));
        QCOMPARE(reason, DrawReason::ThreefoldRepetitionRule);
    }

    void fiveFoldRepetitionRule()
    {
        BoardState state = BoardState::newGame();
        QVERIFY(state.move("Nf3"));
        QVERIFY(state.move("Nf6"));
        QVERIFY(state.move("Ng1"));
        QVERIFY(state.move("Ng8"));
        QVERIFY(state.move("Nf3"));
        QVERIFY(state.move("Nf6"));
        QVERIFY(state.move("Ng1"));
        QVERIFY(state.move("Ng8"));
        QVERIFY(state.move("Nf3"));
        QVERIFY(state.move("Nf6"));
        QVERIFY(state.move("Ng1"));
        QVERIFY(state.move("Ng8"));
        QVERIFY(state.move("Nf3"));
        QVERIFY(state.move("Nf6"));
        QVERIFY(state.move("Ng1"));
        QVERIFY(state.move("Ng8"));
        DrawReason reason;
        QVERIFY(state.isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::FivefoldRepetitionRule);
    }

    void fiftyMoveRule()
    {
        BoardState state = BoardState::fromFenString("2r3k1/1q1nbppp/r3p3/3pP3/pPpP4/P1Q2N2/2RN1PPP/2R4K b - b3 100 23");
        DrawReason reason;
        QVERIFY(state.isClaimableDraw(&reason));
        QCOMPARE(reason, DrawReason::FiftyMoveRule);
    }

    void seventyFiveMoveRule()
    {
        BoardState state = BoardState::fromFenString("2r3k1/1q1nbppp/r3p3/3pP3/pPpP4/P1Q2N2/2RN1PPP/2R4K b - b3 149 23");
        QVERIFY(state.move("Kf8"));
        DrawReason reason;
        QVERIFY(state.isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::SeventyFiveMoveRule);
    }

    void deadPosition()
    {
        BoardState state = BoardState::fromFenString("8/2k5/8/8/8/3K4/8/8 w - - 1 1");
        DrawReason reason;
        QVERIFY(state.isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::DeadPosition);
    }

    void compareSquares()
    {
        const Square a1 = Square::fromAlgebraicString("a1");
        QVERIFY(a1 != Square::fromAlgebraicString("a2"));
        QVERIFY(a1 != Square::fromAlgebraicString("b1"));
        QVERIFY(a1 != Square::fromAlgebraicString("b2"));
        QVERIFY(!(a1 != Square::fromAlgebraicString("a1")));
    }

    void deadPositionBishops()
    {
        DrawReason reason;
        // Both on dark squares.
        QVERIFY(BoardState::fromFenString("4kb2/8/8/8/8/8/8/2B1K3 w - - 0 1").isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::DeadPosition);
        // Both on light squares.
        QVERIFY(BoardState::fromFenString("2b1k3/8/8/8/8/8/8/4KB2 w - - 0 1").isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::DeadPosition);
        // One of each.
        QVERIFY(!BoardState::fromFenString("2b1k3/8/8/8/8/8/8/2B1K3 w - - 0 1").isAutomaticDraw());
        QVERIFY(!BoardState::fromFenString("4kb2/8/8/8/8/8/8/4KB2 w - - 0 1").isAutomaticDraw());
    }

    void deadPositionBishopsAndKnight()
    {
        QVERIFY(!BoardState::fromFenString("4kb2/8/8/8/8/8/8/1NB1K3 w - - 0 1").isAutomaticDraw());
    }

    void checkmateIsNotDraw()
    {
        // The last move was also the 75th without a capture or pawn move.
        const BoardState state = BoardState::fromFenString("R5k1/5ppp/8/8/8/8/8/6K1 b - - 150 90");
        QVERIFY(state.isCheckmate());
        DrawReason reason = DrawReason::Stalemate;
        QVERIFY(!state.isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::None);
    }

    void moveRulesAfterLimit()
    {
        const QString position = "4k3/8/8/8/8/8/8/R3K3 w - - %1 80";
        DrawReason reason;
        QVERIFY(!BoardState::fromFenString(position.arg(99)).isClaimableDraw());
        QVERIFY(BoardState::fromFenString(position.arg(101)).isClaimableDraw(&reason));
        QCOMPARE(reason, DrawReason::FiftyMoveRule);
        QVERIFY(!BoardState::fromFenString(position.arg(149)).isAutomaticDraw());
        QVERIFY(BoardState::fromFenString(position.arg(151)).isAutomaticDraw(&reason));
        QCOMPARE(reason, DrawReason::SeventyFiveMoveRule);
    }

    void repetitionRulesAfterLimit()
    {
        BoardState state = BoardState::newGame();
        for (int count=2;count<=6;++count) {
            for (const char *move : { "Nf3", "Nf6", "Ng1", "Ng8" })
                QVERIFY(state.move(QString(move)));
            DrawReason reason;
            QCOMPARE(state.isClaimableDraw(&reason), count >= 3);
            QCOMPARE(reason, count >= 3 ? DrawReason::ThreefoldRepetitionRule : DrawReason::None);
            QCOMPARE(state.isAutomaticDraw(&reason), count >= 5);
            QCOMPARE(reason, count >= 5 ? DrawReason::FivefoldRepetitionRule : DrawReason::None);
        }
    }

    void repetitionEnPassant()
    {
        // No black pawn can capture, so the position after the first move
        // is the same as when it is repeated.
        BoardState state = BoardState::newGame();
        QVERIFY(state.move("e4"));
        for (int i=0;i<2;++i) {
            QVERIFY(!state.isClaimableDraw());
            for (const char *move : { "Nf6", "Nf3", "Ng8", "Ng1" })
                QVERIFY(state.move(QString(move)));
        }
        QVERIFY(state.isClaimableDraw());
        // Here one can, the first time only.
        state = BoardState::fromFenString("rnbqkbnr/ppp1pppp/8/8/3p4/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        QVERIFY(state.move("e4"));
        for (int i=0;i<2;++i) {
            for (const char *move : { "Nf6", "Nf3", "Ng8", "Ng1" })
                QVERIFY(state.move(QString(move)));
        }
        QVERIFY(!state.isClaimableDraw());
    }

    void rejectedMoveHistory()
    {
        BoardState state = BoardState::newGame();
        // An empty square and then the other player's pawn.
        QVERIFY(!state.move(Square::fromAlgebraicString("e4"), Square::fromAlgebraicString("e5")));
        QVERIFY(!state.move(Square::fromAlgebraicString("e7"), Square::fromAlgebraicString("e5")));
        QVERIFY(state.history.isEmpty());
        QVERIFY(state.move(Square::fromAlgebraicString("e2"), Square::fromAlgebraicString("e4")));
        QCOMPARE(state.history.size(), 1);
    }

    void defaultState()
    {
        // Construct it in memory that is not already zero.
        alignas(BoardState) unsigned char memory[sizeof(BoardState)];
        memset(memory, 0x55, sizeof(memory));
        BoardState *state = new (memory) BoardState;
        const bool castling = state->whiteKingsideCastlingAvailable || state->whiteQueensideCastlingAvailable ||
                              state->blackKingsideCastlingAvailable || state->blackQueensideCastlingAvailable;
        const Colour activeColour = state->activeColour;
        const int halfMoveClock = state->halfMoveClock;
        const bool valid = state->isValid();
        state->~BoardState();
        QVERIFY(!castling);
        QVERIFY(activeColour == Colour::White);
        QCOMPARE(halfMoveClock, 0);
        QVERIFY(!valid);
    }

    void malformedFenRecord_data()
    {
        QTest::addColumn<QString>("fen");
        QTest::newRow("too few rows") << "8/8 w - - 0 1";
        QTest::newRow("short row") << "8/8/8/8/8/8/8/7 w - - 0 1";
        QTest::newRow("no pieces") << " w - - 0 1";
        QTest::newRow("separator") << "8x8/8/8/8/8/8/8 w - - 0 1";
        QTest::newRow("too many rows") << "8/8/8/8/8/8/8/8/8 w - - 0 1";
        QTest::newRow("colour") << "4k3/8/8/8/8/8/8/4K3 x - - 0 1";
    }
    void malformedFenRecord()
    {
        QFETCH(QString, fen);
        QVERIFY(!BoardState::fromFenString(fen).isValid());
    }

    void isLegalPawnRank()
    {
        IllegalBoardReason reason;
        for (const char *fen : { "4k2P/8/8/8/8/8/8/4K3 b - - 0 1", "4k2p/8/8/8/8/8/8/4K3 w - - 0 1",
                                 "4k3/8/8/8/8/8/8/P3K3 w - - 0 1", "4k3/8/8/8/8/8/8/p3K3 w - - 0 1" }) {
            QVERIFY(!BoardState::fromFenString(fen).isLegal(&reason));
            QCOMPARE(reason, IllegalBoardReason::PawnOnFirstOrLastRank);
        }
        QVERIFY(BoardState::fromFenString("4k3/P6p/8/8/8/8/p6P/4K3 w - - 0 1").isLegal(&reason));
        QCOMPARE(reason, IllegalBoardReason::None);
    }
};

QTEST_MAIN(TestBoardState)

#include "tst_boardstate.moc"

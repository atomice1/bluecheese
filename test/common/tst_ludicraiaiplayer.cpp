/*
 * bluecheese
 * Copyright (C) 2026 Chris January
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

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTest>

#include "chessboard.h"
#include "ludicraiaiplayer.h"

using namespace Chessboard;

class TestLudicraiAiPlayer : public QObject
{
    Q_OBJECT
private:
    static const int Timeout = 20000; // for debug builds

    static QString moveToString(const QList<QVariant>& arguments)
    {
        return Square(arguments[0].toInt(), arguments[1].toInt()).toString() +
               Square(arguments[2].toInt(), arguments[3].toInt()).toString();
    }

private slots:
    void bestMove_data()
    {
        QTest::addColumn<QString>("fen");
        QTest::addColumn<int>("elo");
        QTest::addColumn<QString>("move");
        QTest::newRow("mate in one, weakest") << "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1" << 600 << "a1a8";
        QTest::newRow("mate in one, black") << "r5k1/5ppp/8/8/8/8/5PPP/6K1 b - - 0 1" << 1000 << "a8a1";
        QTest::newRow("mate in two") << "6k1/3r1ppp/8/8/8/8/3R1PPP/3R2K1 w - - 0 1" << 1200 << "d2d7";
        QTest::newRow("take a loose queen") << "4k3/8/8/3q4/8/4N3/8/4K3 w - - 0 1" << 1000 << "e3d5";
        QTest::newRow("only move") << "7k/8/8/8/8/8/5q2/7K w - - 0 1" << 1200 << "";
    }
    void bestMove()
    {
        QFETCH(QString, fen);
        QFETCH(int, elo);
        QFETCH(QString, move);
        const BoardState state = BoardState::fromFenString(fen);
        QVERIFY(state.isValid());
        LudicraiAiPlayer player(state.activeColour);
        QSignalSpy requestMoveSpy(&player, &AiPlayer::requestMove);
        QSignalSpy requestPromotionSpy(&player, &AiPlayer::requestPromotion);
        player.setStrength(elo);
        player.start(state);
        if (move.isEmpty()) { // stalemate
            QVERIFY(!requestMoveSpy.wait(200));
            return;
        }
        QVERIFY(requestMoveSpy.wait(Timeout));
        QCOMPARE(moveToString(requestMoveSpy.first()), move);
        QCOMPARE(requestPromotionSpy.count(), 0);
    }

    void legalMoveAtEveryStrength()
    {
        for (int elo=600;elo<=1200;elo+=100) {
            const BoardState state = BoardState::newGame();
            LudicraiAiPlayer player(Colour::White);
            QSignalSpy requestMoveSpy(&player, &AiPlayer::requestMove);
            player.setStrength(elo);
            player.start(state);
            QVERIFY(requestMoveSpy.wait(Timeout));
            const QList<QVariant> arguments = requestMoveSpy.first();
            QVERIFY(state.isLegalMove(arguments[0].toInt(), arguments[1].toInt(),
                                      arguments[2].toInt(), arguments[3].toInt()));
        }
    }

    // Promoting to a queen is stalemate, but a rook wins.
    void underpromotion()
    {
        const BoardState state = BoardState::fromFenString("8/2P5/1K6/8/8/8/8/k7 w - - 0 1");
        const BoardState stalemate = BoardState::fromFenString("8/5P1k/5K2/8/8/8/8/8 w - - 0 1");
        for (const BoardState& s : { state, stalemate }) {
            LudicraiAiPlayer player(Colour::White);
            QSignalSpy requestMoveSpy(&player, &AiPlayer::requestMove);
            QSignalSpy requestPromotionSpy(&player, &AiPlayer::requestPromotion);
            player.setStrength(1200);
            player.start(s);
            QVERIFY(requestMoveSpy.wait(Timeout));
            QCOMPARE(requestPromotionSpy.count(), 1);
            const Piece piece = requestPromotionSpy.first()[0].value<Piece>();
            player.promotionRequired();
            QCOMPARE(requestPromotionSpy.count(), 2);
            QCOMPARE(requestPromotionSpy.last()[0].value<Piece>(), piece);
            BoardState after = s;
            const QList<QVariant> arguments = requestMoveSpy.first();
            QVERIFY(after.move(arguments[0].toInt(), arguments[1].toInt(), arguments[2].toInt(), arguments[3].toInt()));
            QVERIFY(after.promote(piece));
            QVERIFY(after.hasLegalMove() || after.isCheckmate());
        }
    }

    // White is winning, so must not repeat the position.
    void avoidsRepetition()
    {
        BoardState state = BoardState::fromFenString("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        for (int i=0;i<4;++i) {
            LudicraiAiPlayer player(Colour::White);
            QSignalSpy requestMoveSpy(&player, &AiPlayer::requestMove);
            player.start(state);
            QVERIFY(requestMoveSpy.wait(Timeout));
            const QList<QVariant> arguments = requestMoveSpy.first();
            BoardState after = state;
            QVERIFY(after.move(arguments[0].toInt(), arguments[1].toInt(), arguments[2].toInt(), arguments[3].toInt()));
            // Pretend that the position has already occurred.
            QVERIFY(!state.history.contains(after.key()));
            state.history.append(after.key());
        }
    }

    void cancelStopsSearch()
    {
        LudicraiAiPlayer player(Colour::White);
        QSignalSpy requestMoveSpy(&player, &AiPlayer::requestMove);
        player.setStrength(1200);
        const BoardState state = BoardState::fromFenString(
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        player.start(state);
        player.cancel();
        QVERIFY(!requestMoveSpy.wait(500));
        // It can still be used again afterwards.
        player.start(state);
        QVERIFY(requestMoveSpy.wait(Timeout));
        QCOMPARE(requestMoveSpy.count(), 1);
    }

    void destroyWhileSearching()
    {
        QElapsedTimer timer;
        const BoardState state = BoardState::fromFenString(
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        {
            LudicraiAiPlayer player(Colour::White);
            player.setStrength(1200);
            player.start(state);
            timer.start();
        }
        QVERIFY(timer.elapsed() < 500);
    }

    void onlyTheLastSearchCounts()
    {
        LudicraiAiPlayer player(Colour::White);
        QSignalSpy requestMoveSpy(&player, &AiPlayer::requestMove);
        for (int i=0;i<10;++i)
            player.start(BoardState::newGame());
        QVERIFY(requestMoveSpy.wait(Timeout));
        QVERIFY(!requestMoveSpy.wait(500));
        QCOMPARE(requestMoveSpy.count(), 1);
    }

    void assistance()
    {
        // The queen can be taken for nothing, or White can lose the rook.
        const BoardState state = BoardState::fromFenString("3qk3/8/8/8/8/8/8/3RK3 w - - 0 1");
        const auto moves = state.sortedLegalMoves();
        LudicraiAiPlayer player(Colour::White);
        QList<QList<AssistanceColour> > results;
        connect(&player, &AiPlayer::assistance, &player, [&results](QList<AssistanceColour>& colours) {
            results.append(colours);
        });
        player.startAssistance(state); // level 1: none
        QTest::qWait(200);
        QCOMPARE(results.count(), 0);
        for (int level=2;level<=6;++level) {
            results.clear();
            player.setAssistanceLevel(level);
            player.startAssistance(state);
            QTRY_COMPARE_WITH_TIMEOUT(results.count(), 1, Timeout);
            const QList<AssistanceColour> colours = results.first();
            QCOMPARE(colours.count(), moves.count());
            for (int i=0;i<moves.count();++i) {
                const QString move = moves[i].first.toString() + moves[i].second.toString();
                if (move == QLatin1String("d1d8"))
                    QCOMPARE(colours[i], AssistanceColour::Green);
                else if (move == QLatin1String("d1d7"))
                    QCOMPARE(colours[i], AssistanceColour::Red);
            }
            if (level == 6)
                QCOMPARE(colours.count(AssistanceColour::Green), 1);
        }
    }
};

QTEST_MAIN(TestLudicraiAiPlayer)

#include "tst_ludicraiaiplayer.moc"

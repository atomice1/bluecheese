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

#include <QRandomGenerator>
#include <QSet>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <type_traits>
#include <vector>

#include "ludicrai/AiPlayer.hpp"

#include "ludicraiaiplayer.h"

// The rules of chess, in the form that ludicrai needs them.
namespace {

using Chessboard::BoardState;
using Chessboard::Colour;
using Chessboard::ColouredPiece;
using Chessboard::Piece;
using Chessboard::Square;

const int WinScore = 1000000;

// Piece values in centipawns, indexed by Piece.
const int PieceValues[] = { 0, 100, 500, 320, 330, 900, 0 };

// Bonuses in centipawns for a piece on a square, indexed by Piece. They are from
// White's point of view with the eighth rank first. These are the tables of
// the "Simplified Evaluation Function" by Tomasz Michniewski.
const int SquareValues[][64] = {
    {},
    { // Pawn
         0,  0,  0,  0,  0,  0,  0,  0,
        50, 50, 50, 50, 50, 50, 50, 50,
        10, 10, 20, 30, 30, 20, 10, 10,
         5,  5, 10, 25, 25, 10,  5,  5,
         0,  0,  0, 20, 20,  0,  0,  0,
         5, -5,-10,  0,  0,-10, -5,  5,
         5, 10, 10,-20,-20, 10, 10,  5,
         0,  0,  0,  0,  0,  0,  0,  0 },
    { // Rook
         0,  0,  0,  0,  0,  0,  0,  0,
         5, 10, 10, 10, 10, 10, 10,  5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
         0,  0,  0,  5,  5,  0,  0,  0 },
    { // Knight
       -50,-40,-30,-30,-30,-30,-40,-50,
       -40,-20,  0,  0,  0,  0,-20,-40,
       -30,  0, 10, 15, 15, 10,  0,-30,
       -30,  5, 15, 20, 20, 15,  5,-30,
       -30,  0, 15, 20, 20, 15,  0,-30,
       -30,  5, 10, 15, 15, 10,  5,-30,
       -40,-20,  0,  5,  5,  0,-20,-40,
       -50,-40,-30,-30,-30,-30,-40,-50 },
    { // Bishop
       -20,-10,-10,-10,-10,-10,-10,-20,
       -10,  0,  0,  0,  0,  0,  0,-10,
       -10,  0,  5, 10, 10,  5,  0,-10,
       -10,  5,  5, 10, 10,  5,  5,-10,
       -10,  0, 10, 10, 10, 10,  0,-10,
       -10, 10, 10, 10, 10, 10, 10,-10,
       -10,  5,  0,  0,  0,  0,  5,-10,
       -20,-10,-10,-10,-10,-10,-10,-20 },
    { // Queen
       -20,-10,-10, -5, -5,-10,-10,-20,
       -10,  0,  0,  0,  0,  0,  0,-10,
       -10,  0,  5,  5,  5,  5,  0,-10,
        -5,  0,  5,  5,  5,  5,  0, -5,
         0,  0,  5,  5,  5,  5,  0, -5,
       -10,  5,  5,  5,  5,  5,  0,-10,
       -10,  0,  5,  0,  0,  0,  0,-10,
       -20,-10,-10, -5, -5,-10,-10,-20 },
    { // King
       -30,-40,-40,-50,-50,-40,-40,-30,
       -30,-40,-40,-50,-50,-40,-40,-30,
       -30,-40,-40,-50,-50,-40,-40,-30,
       -30,-40,-40,-50,-50,-40,-40,-30,
       -20,-30,-30,-40,-40,-30,-30,-20,
       -10,-20,-20,-20,-20,-20,-20,-10,
        20, 20,  0,  0,  0,  0, 20, 20,
        20, 30, 10,  0,  0, 10, 30, 20 }
};
const int KingEndgameSquareValues[64] = {
       -50,-40,-30,-20,-20,-30,-40,-50,
       -30,-20,-10,  0,  0,-10,-20,-30,
       -30,-10, 20, 30, 30, 20,-10,-30,
       -30,-10, 30, 40, 40, 30,-10,-30,
       -30,-10, 30, 40, 40, 30,-10,-30,
       -30,-10, 20, 30, 30, 20,-10,-30,
       -30,-30,  0,  0,  0,  0,-30,-30,
       -50,-30,-30,-30,-30,-30,-30,-50
};

struct Game
{
    explicit Game(const std::atomic<bool>& cancelled_) : cancelled(cancelled_) {}
    const std::atomic<bool>& cancelled;
    // Positions that have already occurred in the game.
    QSet<QByteArray> previousPositions;
    // Random errors in the values of squares to make the player weaker and
    // to vary its moves. Indexed by ColouredPiece, then by square.
    std::array<std::array<int, 64>, 0x30> errors {};
};

enum class Outcome {
    Unknown,
    InProgress,
    Draw,
    Checkmate // of the active player
};

struct GameState
{
    GameState() : board(BoardState::newGame()) {}
    explicit GameState(const BoardState& board_) : board(board_)
    {
        // This is copied for every move, and Game has what is needed from it.
        board.history.clear();
    }
    bool operator==(const GameState& other) const
    {
        return ply == other.ply && board.halfMoveClock == other.board.halfMoveClock &&
               board.key() == other.board.key();
    }
    BoardState board;
    int ply {}; // since the start of the search
    // Remembers the result of StateCompanion::outcome() as it is slow.
    mutable Outcome outcome { Outcome::Unknown };
};

using UndoData = GameState;

struct Move
{
    Square from;
    Square to;
    Piece promotion { Piece::Queen }; // only used if the move is a promotion
    bool operator==(const Move& other) const
    {
        return from == other.from && to == other.to && promotion == other.promotion;
    }
    void operator()(const Game&, GameState& state, UndoData& undoData) const
    {
        undoData = state;
        bool promotionRequired = false;
        state.board.move(from, to, &promotionRequired);
        if (promotionRequired)
            state.board.promote(promotion);
        state.board.history.clear();
        state.ply++;
        state.outcome = Outcome::Unknown;
    }
    void undo(const Game&, GameState& state, const UndoData& undoData) const
    {
        state = undoData;
    }
};

struct MoveGenerator : public std::vector<Move>
{
    MoveGenerator(const Game&, const GameState& state)
    {
        const auto legalMoves = state.board.legalMoves();
        reserve(legalMoves.size());
        for (const auto& pair : legalMoves) {
            const Square& from = pair.first;
            const Square& to = pair.second;
            if (state.board[from].piece() == Piece::Pawn && (to.row == 0 || to.row == 7)) {
                for (Piece promotion : { Piece::Queen, Piece::Knight, Piece::Rook, Piece::Bishop })
                    push_back(Move { from, to, promotion });
            } else {
                push_back(Move { from, to });
            }
        }
    }
};

// Used to search the moves that are likely to be best first, which makes the
// search faster: captures of valuable pieces by less valuable ones.
struct MoveEvaluator
{
    explicit MoveEvaluator(const Game&) {}
    int operator()(const GameState& state, const Move& move) const
    {
        const Piece piece = state.board[move.from].piece();
        const ColouredPiece captured = state.board[move.to];
        int score = 0;
        if (captured.isValid())
            score += 10 * PieceValues[static_cast<int>(captured.piece())] -
                     PieceValues[static_cast<int>(piece)] / 10 + 1000;
        if (piece == Piece::Pawn && (move.to.row == 0 || move.to.row == 7))
            score += PieceValues[static_cast<int>(move.promotion)];
        return score;
    }
};

struct StateCompanion
{
    explicit StateCompanion(const Game& game) : m_game(game) {}
    Colour currentPlayer(const GameState& state) const
    {
        return state.board.activeColour;
    }
    bool isGameOver(const GameState& state) const
    {
        // Every state looks like the end of the game once the search has been
        // cancelled, so it finishes straight away. The result is not used.
        if (m_game.cancelled)
            return true;
        if (state.outcome == Outcome::Unknown)
            state.outcome = outcome(state);
        return state.outcome != Outcome::InProgress;
    }
private:
    Outcome outcome(const GameState& state) const
    {
        if (!state.board.hasLegalMove())
            return state.board.isCheck() ? Outcome::Checkmate : Outcome::Draw;
        // The opponent could claim a draw, or is on the way to it. The first
        // state is still being played, whatever has happened before.
        if (state.ply > 0 && state.board.halfMoveClock >= 100)
            return Outcome::Draw;
        if (state.ply == 1 && m_game.previousPositions.contains(state.board.key()))
            return Outcome::Draw;
        return Outcome::InProgress;
    }
    const Game& m_game;
};

using Maximizing = ludicrai::DefaultMaximizing<Game, GameState, StateCompanion>;

class StateEvaluator
{
public:
    StateEvaluator(const Game& game, const Maximizing& maximizing) :
        m_game(game),
        m_player(maximizing.player())
    {
    }
    // ludicrai always calls StateCompanion::isGameOver() first.
    int operator()(const GameState& state) const
    {
        switch (state.outcome) {
        case Outcome::Draw:
            return 0;
        case Outcome::Checkmate: {
            // Win as soon as possible and lose as late as possible.
            const int score = WinScore - state.ply;
            return state.board.activeColour == m_player ? -score : score;
        }
        default:
            break;
        }
        // Indexed by whether the pieces belong to this player.
        int score[2] = {};
        int material[2] = {}; // not including pawns
        int pawns[2] = {};
        Square kings[2];
        for (int row=0;row<8;++row) {
            for (int col=0;col<8;++col) {
                const ColouredPiece piece = state.board[row][col];
                if (!piece.isValid())
                    continue;
                const int own = piece.colour() == m_player;
                const int type = static_cast<int>(piece.piece());
                score[own] += m_game.errors[piece][row * 8 + col];
                if (piece.piece() == Piece::King) {
                    kings[own] = Square(row, col);
                    continue;
                }
                score[own] += PieceValues[type] + SquareValues[type][square(piece.colour(), row, col)];
                if (piece.piece() == Piece::Pawn)
                    pawns[own]++;
                else
                    material[own] += PieceValues[type];
            }
        }
        const bool endgame = material[0] <= EndgameMaterial && material[1] <= EndgameMaterial;
        for (int own=0;own<2;++own) {
            if (!kings[own].isValid())
                continue;
            const Colour colour = own ? m_player : Chessboard::invertColour(m_player);
            const int index = square(colour, kings[own].row, kings[own].col);
            score[own] += endgame ? KingEndgameSquareValues[index] :
                                    SquareValues[static_cast<int>(Piece::King)][index];
        }
        for (int own=0;own<2;++own) {
            // Drive a lone king to the edge of the board to checkmate it.
            if (material[!own] == 0 && pawns[!own] == 0 && material[own] >= 500 &&
                kings[0].isValid() && kings[1].isValid()) {
                const Square& king = kings[!own];
                score[own] += 10 * (std::max(3 - king.row, king.row - 4) + std::max(3 - king.col, king.col - 4));
                score[own] += 4 * (14 - std::abs(kings[0].row - kings[1].row) - std::abs(kings[0].col - kings[1].col));
            }
        }
        return score[1] - score[0];
    }
private:
    // A queen and a minor piece, or two rooks and a minor piece.
    static constexpr int EndgameMaterial = 1330;

    // The index into the tables of values.
    static int square(Colour colour, int row, int col)
    {
        return (colour == Colour::White ? 7 - row : row) * 8 + col;
    }

    const Game& m_game;
    const Colour m_player;
};

using Player = ludicrai::AiPlayer<ludicrai::GameConfig {
    .Game=std::type_identity<Game>(),
    .GameState=std::type_identity<GameState>(),
    .StateCompanion=std::type_identity<StateCompanion>(),
    .Move=std::type_identity<Move>(),
    .UndoData=std::type_identity<UndoData>(),
    .MoveGenerator=std::type_identity<MoveGenerator>(),
    .StateEvaluator=std::type_identity<StateEvaluator>(),
    .Maximizing=std::type_identity<Maximizing>(),
    .MoveEvaluator=std::type_identity<MoveEvaluator>(),
    .algorithm=ludicrai::Algorithm::MinMax,
    .flags=ludicrai::Flags::SortMoves | ludicrai::Flags::NoAutoSelfTest
}>;

const int MaxMoves = 1000; // i.e. never leave any out
const std::chrono::milliseconds MaxTime(2000);

struct Strength
{
    int maxPlies;
    int maxError; // in centipawns, for each piece
};

// These are only approximate. 1200 drew a short match with Stockfish limited to
// its minimum Elo, about 1320.
Strength strengthFromElo(int elo)
{
    Strength strength;
    if (elo < 800)
        strength.maxPlies = 1;
    else if (elo < 1000)
        strength.maxPlies = 2;
    else if (elo < 1200)
        strength.maxPlies = 3;
    else
        strength.maxPlies = 4;
    strength.maxError = std::clamp((1200 - elo) / 15, 0, 40) + 3;
    return strength;
}

bool findBestMove(const BoardState& board, int elo, const std::atomic<bool>& cancelled, Move& bestMove)
{
    const Strength strength = strengthFromElo(elo);
    Game game(cancelled);
    for (const QByteArray& position : board.history)
        game.previousPositions.insert(position);
    for (auto& errors : game.errors) {
        for (int& error : errors)
            error = QRandomGenerator::global()->bounded(-strength.maxError, strength.maxError + 1);
    }
    Player player(game);
    player.setMaxMoves(MaxMoves);
    player.setAsyncPlies(0);
    player.setMaxPlies(strength.maxPlies);
    player.setMinMaxMaxTime(MaxTime);
    std::vector<Move> bestMoves;
    player(GameState(board), bestMoves);
    if (bestMoves.empty())
        return false;
    bestMove = bestMoves.front();
    return true;
}

const int AssistancePlies = 2; // after the move
const std::chrono::milliseconds AssistanceMaxTime(800); // for all of the moves

// Assistance thresholds in centipawns, indexed by level. They are the same as
// those of StockfishAiPlayer.
const int RedThresholds[] =   { 0, 0, -300, -300, -300, -100, -1 };
const int GreenThresholds[] = { 0, 0, -299, -100,    0,  300,  0 };
const int MaxAssistanceLevel = 6;

// Returns a colour for each of BoardState::sortedLegalMoves().
QList<Chessboard::AssistanceColour> findAssistance(const BoardState& board, int level, const std::atomic<bool>& cancelled)
{
    Game game(cancelled);
    Player player(game);
    player.setMaxMoves(MaxMoves);
    player.setAsyncPlies(0);
    player.setMaxPlies(AssistancePlies);
    const auto moves = board.sortedLegalMoves();
    if (moves.isEmpty())
        return {};
    player.setMinMaxMaxTime(AssistanceMaxTime / moves.size());
    std::vector<int> scores;
    for (const auto& pair : moves) {
        GameState state(board);
        UndoData undoData;
        Move { pair.first, pair.second }(game, state, undoData);
        // The score is for the opponent, as it is now their turn.
        std::vector<Move> bestMoves;
        scores.push_back(-player(state, bestMoves));
    }
    const auto best = std::max_element(scores.cbegin(), scores.cend());
    QList<Chessboard::AssistanceColour> colours;
    for (auto it = scores.cbegin();it != scores.cend();++it) {
        if (it == best || (level != MaxAssistanceLevel && *it >= GreenThresholds[level]))
            colours.append(Chessboard::AssistanceColour::Green);
        else if (*it <= RedThresholds[level])
            colours.append(Chessboard::AssistanceColour::Red);
        else
            colours.append(Chessboard::AssistanceColour::Blue);
    }
    return colours;
}

}

LudicraiAiPlayer::LudicraiAiPlayer(Chessboard::Colour colour, QObject *parent) :
    AiPlayer(colour, parent)
{
}

LudicraiAiPlayer::~LudicraiAiPlayer()
{
    stopSearch();
}

void LudicraiAiPlayer::start(const Chessboard::BoardState& state)
{
    qDebug("LudicraiAiPlayer::start");
    startSearch([this, state, elo = m_elo](const Cancelled& cancelled) {
        Move move;
        if (!findBestMove(state, elo, cancelled, move))
            return;
        const bool promotion = state[move.from].piece() == Piece::Pawn &&
                               (move.to.row == 0 || move.to.row == 7);
        postResult([this, move, promotion]() {
            m_promotion = move.promotion;
            emit requestMove(move.from.row, move.from.col, move.to.row, move.to.col);
            if (promotion)
                emit requestPromotion(move.promotion);
        });
    });
}

void LudicraiAiPlayer::promotionRequired()
{
    emit requestPromotion(m_promotion);
}

void LudicraiAiPlayer::cancel()
{
    // This may be called from another thread.
    QMetaObject::invokeMethod(this, [this]() {
            stopSearch();
        }, Qt::QueuedConnection);
}

void LudicraiAiPlayer::setStrength(int elo)
{
    m_elo = elo;
}

void LudicraiAiPlayer::setAssistanceLevel(int level)
{
    m_assistanceLevel = std::clamp(level, 1, MaxAssistanceLevel);
}

void LudicraiAiPlayer::startAssistance(const Chessboard::BoardState& state)
{
    qDebug("LudicraiAiPlayer::startAssistance -- level = %d", m_assistanceLevel);
    if (m_assistanceLevel == 1)
        return;
    startSearch([this, state, level = m_assistanceLevel](const Cancelled& cancelled) {
        QList<Chessboard::AssistanceColour> colours = findAssistance(state, level, cancelled);
        if (colours.isEmpty())
            return;
        postResult([this, colours]() mutable {
            emit assistance(colours);
        });
    });
}

void LudicraiAiPlayer::startSearch(const std::function<void (const Cancelled&)>& search)
{
    stopSearch();
    m_search = std::async(std::launch::async, search, std::cref(m_searchCancelled));
}

void LudicraiAiPlayer::stopSearch()
{
    if (m_search.valid()) {
        m_searchCancelled = true;
        m_search.get();
        m_searchCancelled = false;
    }
    m_searchSerial++;
}

// Called from the thread of the search.
void LudicraiAiPlayer::postResult(const std::function<void ()>& result)
{
    QMetaObject::invokeMethod(this, [this, result, serial = m_searchSerial]() {
            if (serial == m_searchSerial)
                result();
        }, Qt::QueuedConnection);
}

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

#ifndef LUDICRAIAIPLAYER_H
#define LUDICRAIAIPLAYER_H

#include <QList>

#include <atomic>
#include <functional>
#include <future>

#include "aiplayer.h"

// The built-in AI player. It uses the ludicrai game AI library, so unlike
// StockfishAiPlayer it does not need any other software.
class LudicraiAiPlayer : public AiPlayer
{
    Q_OBJECT
public:
    explicit LudicraiAiPlayer(Chessboard::Colour colour, QObject *parent = nullptr);
    ~LudicraiAiPlayer();
    void start(const Chessboard::BoardState& state) override;
    void promotionRequired() override;
    void cancel() override;
    void setStrength(int elo) override;
    void setAssistanceLevel(int level) override;
    void startAssistance(const Chessboard::BoardState& state) override;

private:
    using Cancelled = std::atomic<bool>;

    void startSearch(const std::function<void (const Cancelled&)>& search);
    void stopSearch();
    void postResult(const std::function<void ()>& result);

    // The search runs in its own thread so that this object can still respond
    // to requests, e.g. to cancel it. There is at most one search at a time.
    std::future<void> m_search;
    Cancelled m_searchCancelled {};
    // Used to ignore the results of searches that have been stopped. Only
    // changed while no search is running.
    long m_searchSerial {};
    Chessboard::Piece m_promotion { Chessboard::Piece::Queen };
    int m_elo { 1000 };
    int m_assistanceLevel { 1 };
};

#endif // LUDICRAIAIPLAYER_H

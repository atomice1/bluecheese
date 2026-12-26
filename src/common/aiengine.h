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

#ifndef AIENGINE_H
#define AIENGINE_H

#include <QMetaType>

enum class AiEngine {
    BuiltIn,
    Stockfish
};

Q_DECLARE_METATYPE(AiEngine)

#endif // AIENGINE_H

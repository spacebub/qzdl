/*
 * This file is part of qZDL
 * Copyright (C) 2026  spacebub
 *
 * qZDL is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

#include <blend2d/blend2d.h>

namespace Mark {

// The application's own icon, compiled in. 128 or 256, decoded once.
const BLImage &of(int side);

// Width of the wordmark for each unit of height.
inline constexpr double WORDMARK_ASPECT = 846.0 / 230.0;

// The name as artwork, `tall` pixels high, in the tones for a dark or a light ground. Drawn anew each time.
[[nodiscard]] BLImage wordmark(int tall, bool dark);

}

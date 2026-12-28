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

#include <array>

#include "core/config/Schema.h"
#include "core/launch/Feature.h"

namespace NetTexts {

// A multiplayer setting kept as typed.
struct Text {
    Dialect::Feature feature;

    // The key in zdl.json, then the key in a .zdl.
    const char *key;
    const char *iniKey;
};

inline constexpr std::array ALL = [] {
    using enum Dialect::Feature;

    return std::to_array<Text>({
            {fragLimit, ProfileKey::FRAG_LIMIT, IniKey::FRAG_LIMIT},
            {timeLimit, ProfileKey::TIME_LIMIT, IniKey::TIME_LIMIT},
            {pointLimit, ProfileKey::POINT_LIMIT, IniKey::POINT_LIMIT},
            {winLimit, ProfileKey::WIN_LIMIT, IniKey::WIN_LIMIT},
            {duelLimit, ProfileKey::DUEL_LIMIT, IniKey::DUEL_LIMIT},
            {waveLimit, ProfileKey::WAVE_LIMIT, IniKey::WAVE_LIMIT},
            {lives, ProfileKey::LIVES, IniKey::LIVES},
            {serverName, ProfileKey::SERVER_NAME, IniKey::SERVER_NAME},
            {password, ProfileKey::PASSWORD, IniKey::PASSWORD},
            {joinPassword, ProfileKey::JOIN_PASSWORD, IniKey::JOIN_PASSWORD},
    });
}();

}

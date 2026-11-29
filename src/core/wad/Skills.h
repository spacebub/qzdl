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

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Skills {

enum class Game : std::uint8_t {
    unknown,
    doom,
    heretic,
    hexen,
    strife,
    chex,
};

// A skill block or a clearskills of a MAPINFO.
struct Edit {
    // Empty for clearskills.
    std::string id;

    // Empty when the block has no Name, or names a string that cannot be found.
    std::string name;
};

// Told by the lump names of the IWAD, uppercase.
[[nodiscard]] Game gameOf(std::span<const std::string> lumps);

// In the order of the text. A $ name is kept as written.
[[nodiscard]] std::vector<Edit> parse(std::string_view mapinfo);

// Looks up each $ name in the [enu] and [default] strings of a LANGUAGE, then in the strings the port comes with.
void translate(std::vector<Edit> &edits, std::string_view language);

// The five skills of the game, named as its menu names them. Hexen names them after the player class, so it gets
// short labels, as does a game that cannot be told.
[[nodiscard]] std::vector<Edit> ofGame(Game game);

// clearskills empties the list, a skill with the id of one in it replaces that one, and any other goes at the end.
void apply(std::vector<Edit> &list, std::span<const Edit> edits);

// A skill without a name, such as one with only a picture, shows its id.
[[nodiscard]] std::vector<std::string> shown(std::span<const Edit> list);

}

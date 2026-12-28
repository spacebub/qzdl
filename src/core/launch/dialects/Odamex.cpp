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

#include <array>

#include "core/launch/dialects/Dialects.h"

namespace Dialect::dialects {

namespace {

// A release ignores a switch it does not know, so there are no version rows.
constexpr std::array ODAMEX_CHANGES = std::to_array<Spelling>({
        {joins, {"-connect"}},
        {pistolStart, {"-pistolstart", "Starts every map with only the pistol."}},
        {coopSpawns, {"-coop-things"}},
        {cheats, {"+sv_allowcheats", "Allows cheats on a skill that turns them off, such as Nightmare.", "1"}},
        {doubleAmmo, {"+sv_doubleammo", "Ammo pickups give twice as much.", "1"}},
});

}

// The rules of a game are cvars of their own, with no flag words. It has no switch for a save or for its folder.
constexpr Traits ODAMEX_TRAITS = defined({
        .features = COMMON | recognised | iwad | configFile | map | respawn | mapinfoSkills | nomusic | pistolStart
                    | coopSpawns | cheats | doubleAmmo | clientStartsMap | writesPatches,
        .saveExt = ".ods",
        .configName = "odamex",
        .changes = ODAMEX_CHANGES,
        .addons = Addons::WADS | Addons::Type::dehacked | Addons::Type::demo | Addons::Type::config,
        .dialect = Dialect::odamex,
        .netgame = Netgames::prboom,
        .line = PortLine::none,
});

}

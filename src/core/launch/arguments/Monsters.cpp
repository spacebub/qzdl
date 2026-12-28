/*
 * This file is part of qZDL
 * Copyright (C) 2007-2010  Cody Harris
 * Copyright (C) 2018-2019  Lcferrum
 * Copyright (C) 2023-2026  spacebub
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
#include <string>
#include <vector>

#include "core/launch/arguments/Line.h"

namespace Arguments {

using Dialect::Feature;

namespace {

constexpr int NO_MONSTERS = 1;
constexpr int FAST = 2;
constexpr int RESPAWN = 3;
constexpr int FAST_AND_RESPAWN = 4;

constexpr std::array MONSTERS = {NO_MONSTERS, FAST, RESPAWN, FAST_AND_RESPAWN};

constexpr std::array MONSTER_SWITCHES = {Feature::noMonsters, Feature::fast, Feature::respawn};

}

void addMonsters(std::vector<std::string> &args, const Profile &profile, const Dialect::Traits &traits) {
    if (const int monsters = playedMonsters(profile.monsters, traits); monsters == NO_MONSTERS) {
        Dialect::add(args, traits, Feature::noMonsters);
    } else if (monsters > NO_MONSTERS) {
        if (monsters % 2 == 0) {
            Dialect::add(args, traits, Feature::fast);
        }

        if (monsters >= RESPAWN) {
            Dialect::add(args, traits, Feature::respawn);
        }
    }
}

std::vector<int> monsterChoices(const Dialect::Traits &traits) {
    std::vector<int> out;

    for (const int value : MONSTERS) {
        if (playedMonsters(value, traits) == value) {
            out.push_back(value);
        }
    }

    return out;
}

int playedMonsters(const int monsters, const Dialect::Traits &traits) {
    if (monsters < NO_MONSTERS) {
        return monsters;
    }

    if (monsters == NO_MONSTERS) {
        return traits.has(Feature::noMonsters) ? NO_MONSTERS : 0;
    }

    const bool fast = monsters % 2 == 0 && traits.has(Feature::fast);
    const bool respawn = monsters >= RESPAWN && traits.has(Feature::respawn);

    if (respawn) {
        return fast ? FAST_AND_RESPAWN : RESPAWN;
    }

    return fast ? FAST : 0;
}

std::string monstersHint(const Dialect::Traits &traits) {
    std::string out;

    for (const Feature feature : MONSTER_SWITCHES) {
        if (!traits.has(feature) || Dialect::arg(traits, feature).refused == 0) {
            continue;
        }

        if (!out.empty()) {
            out += ' ';
        }

        out += Dialect::describe(traits, feature);
    }

    return out;
}

}

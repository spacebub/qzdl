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

#include <algorithm>
#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "ttk/system/Text.h"

#include "core/wad/Script.h"
#include "core/wad/Skills.h"

using namespace ttk;

namespace Skills {

namespace {

struct Sign {
    std::string_view lump;
    Game game;
};

// After iwadinfo.txt of GZDoom. The earliest sign the IWAD holds wins. Doom holds W94_1 too, so Chex goes by its
// zombie sprite.
constexpr std::array SIGNS = std::to_array<Sign>({
        {"WINNOWR", Game::hexen},
        {"CLUS1MSG", Game::hexen},
        {"ENDSTRF", Game::strife},
        {"I_RELB", Game::strife},
        {"POSSH0M0", Game::chex},
        {"FLMBA1", Game::chex},
        {"MUS_E1M1", Game::heretic},
        {"BLASPHEM", Game::heretic},
        {"E1M1", Game::doom},
        {"MAP01", Game::doom},
});

struct Named {
    Game game;
    std::string_view key;
    std::string_view text;
};

// From language.csv of GZDoom, five to a game, from the easiest.
constexpr std::array NAMED = std::to_array<Named>({
        {Game::doom, "SKILL_BABY", "I'm too young to die."},
        {Game::doom, "SKILL_EASY", "Hey, not too rough."},
        {Game::doom, "SKILL_NORMAL", "Hurt me plenty."},
        {Game::doom, "SKILL_HARD", "Ultra-Violence."},
        {Game::doom, "SKILL_NIGHTMARE", "Nightmare!"},
        {Game::heretic, "MNU_WETNURSE", "Thou needeth a Wet-Nurse"},
        {Game::heretic, "MNU_YELLOWBELLIES", "Yellowbellies-R-Us"},
        {Game::heretic, "MNU_BRINGEST", "Bringest Them Oneth"},
        {Game::heretic, "MNU_SMITE", "Thou art a Smite-Meister"},
        {Game::heretic, "MNU_BLACKPLAGUE", "Black Plague Possesses Thee"},
        {Game::strife, "SSKILL_BABY", "Training"},
        {Game::strife, "SSKILL_EASY", "Rookie"},
        {Game::strife, "SSKILL_NORMAL", "Veteran"},
        {Game::strife, "SSKILL_HARD", "Elite"},
        {Game::strife, "SSKILL_NIGHTMARE", "Bloodbath"},
        {Game::chex, "CSKILL_BABY", "Easy does it"},
        {Game::chex, "CSKILL_EASY", "Not so sticky"},
        {Game::chex, "CSKILL_NORMAL", "Gobs of goo"},
        {Game::chex, "CSKILL_HARD", "Extreme Ooze"},
        {Game::chex, "CSKILL_NIGHTMARE", "Super Slimey!"},
});

constexpr std::array<std::string_view, 5> IDS = {"baby", "easy", "normal", "hard", "nightmare"};
constexpr std::array<std::string_view, 5> SHORT = {"V. Easy", "Easy", "Medium", "Hard", "V. Hard"};

void lookUp(std::vector<Edit> &edits, const std::string_view key, const std::string_view text) {
    for (Edit &each : edits) {
        if (each.name.starts_with('$') && Text::iequals(std::string_view(each.name).substr(1), key)) {
            each.name = text;
        }
    }
}

}

Game gameOf(const std::span<const std::string> lumps) {
    size_t best = SIGNS.size();

    for (const std::string &lump : lumps) {
        for (size_t at = 0; at < best; ++at) {
            if (SIGNS.at(at).lump == lump) {
                best = at;
            }
        }
    }

    return best < SIGNS.size() ? SIGNS.at(best).game : Game::unknown;
}

std::vector<Edit> parse(const std::string_view mapinfo) {
    std::vector<Edit> edits;
    Script script(mapinfo, Script::Mode::zdoom);
    int depth = 0;
    bool inSkill = false;

    while (script.next()) {
        if (script.is("{")) {
            // ZDoom reads the rest in C mode once it meets the first brace.
            script.mode(Script::Mode::c);
            ++depth;
        } else if (script.is("}")) {
            depth = std::max(depth - 1, 0);
        } else if (depth > 0) {
            if (inSkill && depth == 1 && script.is("name") && script.next() && script.is("=") && script.next()) {
                edits.back().name = script.token();
            }
        } else if (script.is("clearskills")) {
            edits.emplace_back();
            inSkill = false;
        } else {
            inSkill = script.is("skill") && script.next();

            if (inSkill) {
                edits.push_back({.id = script.token(), .name = {}});
            }
        }
    }

    return edits;
}

void translate(std::vector<Edit> &edits, const std::string_view language) {
    Script script(language, Script::Mode::c);
    bool english = false;

    while (script.next()) {
        if (script.is("[")) {
            english = false;

            while (script.next() && !script.is("]")) {
                english = english || script.is("enu") || script.is("default");
            }

            continue;
        }

        const std::string key = script.token();

        // Anything but a string definition, such as $ifgame, is read a token at a time until one starts.
        if (!script.next() || !script.is("=")) {
            script.unget();

            continue;
        }

        std::string text;

        while (script.next() && !script.is(";")) {
            text += script.token();
        }

        if (english) {
            lookUp(edits, key, text);
        }
    }

    for (const Named &each : NAMED) {
        lookUp(edits, each.key, each.text);
    }

    for (Edit &each : edits) {
        if (each.name.starts_with('$')) {
            each.name.clear();
        }
    }
}

std::vector<Edit> ofGame(const Game game) {
    std::vector<Edit> list;

    for (const Named &each : NAMED) {
        if (each.game == game) {
            list.push_back({.id = std::string(IDS.at(list.size())), .name = std::string(each.text)});
        }
    }

    if (!list.empty()) {
        return list;
    }

    for (size_t at = 0; at < IDS.size(); ++at) {
        list.push_back({.id = std::string(IDS.at(at)), .name = std::string(SHORT.at(at))});
    }

    return list;
}

void apply(std::vector<Edit> &list, const std::span<const Edit> edits) {
    for (const Edit &each : edits) {
        if (each.id.empty()) {
            list.clear();

            continue;
        }

        const auto same =
                std::ranges::find_if(list, [&each](const Edit &kept) { return Text::iequals(kept.id, each.id); });

        if (same == list.end()) {
            list.push_back(each);
        } else {
            *same = each;
        }
    }
}

std::vector<std::string> shown(const std::span<const Edit> list) {
    std::vector<std::string> names;

    names.reserve(list.size());

    for (const Edit &each : list) {
        names.push_back(each.name.empty() ? each.id : each.name);
    }

    return names;
}

}

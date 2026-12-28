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

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "core/launch/Addons.h"

namespace {

using Addons::Type;

TEST(Addons, EveryListedExtensionGivesItsRow) {
    for (const Addons::Row &row : Addons::ROWS) {
        for (const std::string_view extension : row.extensions) {
            if (!extension.empty()) {
                EXPECT_EQ(Addons::typeOf("mod." + std::string(extension)), row.type) << extension;
            }
        }
    }
}

TEST(Addons, TheLastExtensionDecidesInAnyCase) {
    EXPECT_EQ(Addons::typeOf("/mods/Brutal.Doom.V22.PK3"), Type::pk3);
    EXPECT_EQ(Addons::typeOf("map.wad.IWad"), Type::otherWad);
    EXPECT_EQ(Addons::typeOf("map.wad.txt"), Type::none);
}

TEST(Addons, ANameNoRowListsHasNoType) {
    EXPECT_EQ(Addons::typeOf(""), Type::none);
    EXPECT_EQ(Addons::typeOf("."), Type::none);
    EXPECT_EQ(Addons::typeOf("wad"), Type::none);
    EXPECT_EQ(Addons::typeOf("mod."), Type::none);
    EXPECT_EQ(Addons::typeOf("mod.xwad"), Type::none);
    EXPECT_EQ(Addons::typeOf("mod.xipk3"), Type::none);
    EXPECT_EQ(Addons::typeOf("mod.wad/readme"), Type::none);
}

TEST(Addons, ASetHoldsOnlyItsTypes) {
    constexpr Type SET = Type::wad | Type::dehacked;

    EXPECT_TRUE(Addons::has(SET, Type::wad));
    EXPECT_TRUE(Addons::has(SET, Type::dehacked));
    EXPECT_FALSE(Addons::has(SET, Type::zip));
    EXPECT_FALSE(Addons::has(SET, Type::none));
}

}

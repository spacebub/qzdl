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

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <string_view>

namespace PortSaves {

// Calls each with every lump name of a WAD in exact case. The read stops at the end of the file, whatever count the
// header gives. False for a file that is no WAD.
template <typename Each>
bool eachLump(std::istream &in, const Each &each) {
    std::array<char, 12> head{};

    if (!in.read(head.data(), head.size())) {
        return false;
    }

    if (const std::string_view kind(head.data(), 4); kind != "IWAD" && kind != "PWAD") {
        return false;
    }

    const auto word = [&head](const size_t at) {
        std::uint32_t out = 0;

        for (size_t byte = 4; byte > 0; byte--) {
            out = (out << 8U) | static_cast<unsigned char>(head[at + byte - 1]);
        }

        return out;
    };

    std::array<char, 16> entry{};

    in.seekg(static_cast<std::streamoff>(word(8)));

    for (std::uint32_t left = word(4); left > 0 && in.read(entry.data(), entry.size()); --left) {
        const std::string_view name(entry.data() + 8, 8);

        each(name.substr(0, name.find('\0')));
    }

    return true;
}

}

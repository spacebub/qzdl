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

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <tuple>
#include <utility>

namespace Addons {

// What an add-on is to a port. A set of them says what a port loads.
enum class Type : std::uint16_t {
    none = 0,
    wad = 1U << 0U,
    otherWad = 1U << 1U,
    zip = 1U << 2U,
    pk3 = 1U << 3U,
    otherZip = 1U << 4U,
    sevenZip = 1U << 5U,
    folder = 1U << 6U,
    dehacked = 1U << 7U,
    hhe = 1U << 8U,
    seh = 1U << 9U,
    demo = 1U << 10U,
    config = 1U << 11U,
};

// NOLINTBEGIN(clang-analyzer-optin.core.EnumCastOutOfRange): a set holds several types at once.
[[nodiscard]] constexpr Type operator|(const Type one, const Type other) {
    return static_cast<Type>(std::to_underlying(one) | std::to_underlying(other));
}

[[nodiscard]] constexpr Type operator&(const Type one, const Type other) {
    return static_cast<Type>(std::to_underlying(one) & std::to_underlying(other));
}

[[nodiscard]] constexpr Type operator~(const Type one) {
    return static_cast<Type>(static_cast<std::uint16_t>(~std::to_underlying(one)));
}
// NOLINTEND(clang-analyzer-optin.core.EnumCastOutOfRange)

// Whether the set holds any of the types. No set holds none.
[[nodiscard]] constexpr bool has(const Type set, const Type types) {
    return (set & types) != Type::none;
}

// Whether a port that loads the set takes a file of the type. One no type covers is left for the port to judge.
[[nodiscard]] constexpr bool takes(const Type set, const Type type) {
    return type == Type::none || has(set, type);
}

inline constexpr Type WADS = Type::wad | Type::otherWad;
inline constexpr Type ZIPS = Type::zip | Type::pk3 | Type::otherZip;
inline constexpr Type PATCHES = Type::dehacked | Type::hhe | Type::seh;

// What goes behind the switch for add-ons.
inline constexpr Type CONTENT = WADS | ZIPS | Type::sevenZip | Type::folder;
inline constexpr Type EVERY = CONTENT | PATCHES | Type::demo | Type::config;

struct Row {
    Type type{Type::none};

    // In lower case, without the dot. Empty past the last.
    std::array<std::string_view, 3> extensions{};
};

// The one list of what a file is by its extension. A folder has none.
inline constexpr std::array ROWS = std::to_array<Row>({
        {.type = Type::wad, .extensions = {"wad"}},
        {.type = Type::otherWad, .extensions = {"iwad", "pwad"}},
        {.type = Type::zip, .extensions = {"zip"}},
        {.type = Type::pk3, .extensions = {"pk3"}},
        {.type = Type::otherZip, .extensions = {"pkz", "pke", "ipk3"}},
        {.type = Type::sevenZip, .extensions = {"pk7", "ipk7", "7z"}},
        {.type = Type::dehacked, .extensions = {"deh", "bex"}},
        {.type = Type::hhe, .extensions = {"hhe"}},
        {.type = Type::seh, .extensions = {"seh"}},
        {.type = Type::demo, .extensions = {"lmp"}},
        {.type = Type::config, .extensions = {"cfg"}},
});

namespace detail {

// An extension packs into one word, so a lookup compares numbers and never text.
using Key = std::uint32_t;

inline constexpr std::size_t LONGEST = sizeof(Key);

// Takes the letters from the last to the first.
[[nodiscard]] constexpr Key packed(const Key key, const char letter) {
    const char lower = letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;

    return (key << 8U) | static_cast<unsigned char>(lower);
}

struct Table {
    std::array<Key, ROWS.size() * std::tuple_size_v<decltype(Row::extensions)>> keys{};
    std::array<Type, std::tuple_size_v<decltype(keys)>> types{};
    std::size_t count{0};
    bool sound{true};
};

consteval Table index() {
    Table out;

    for (const Row &row : ROWS) {
        for (const std::string_view extension : row.extensions) {
            if (extension.empty()) {
                continue;
            }

            Key key = 0;

            for (std::size_t at = extension.size(); at > 0; --at) {
                key = packed(key, extension[at - 1]);
            }

            out.sound = out.sound && extension.size() <= LONGEST
                        && !std::ranges::contains(std::span(out.keys).first(out.count), key);
            out.keys[out.count] = key;
            out.types[out.count] = row.type;
            ++out.count;
        }
    }

    return out;
}

inline constexpr Table TABLE = index();

static_assert(TABLE.sound, "every extension fits the key and stands in one row");

}

// What a file is by its name. None for an extension no row lists.
[[nodiscard]] constexpr Type typeOf(const std::string_view name) {
    detail::Key key = 0;

    for (std::size_t taken = 0; taken <= detail::LONGEST && taken < name.size(); ++taken) {
        const char letter = name[name.size() - taken - 1];

        if (letter == '.') {
            for (std::size_t at = 0; at < detail::TABLE.count; ++at) {
                if (detail::TABLE.keys[at] == key) {
                    return detail::TABLE.types[at];
                }
            }

            return Type::none;
        }

        key = detail::packed(key, letter);
    }

    return Type::none;
}

[[nodiscard]] constexpr Type typeOf(const std::string_view name, const bool folder) {
    return folder ? Type::folder : typeOf(name);
}

}

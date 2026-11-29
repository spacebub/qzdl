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
#include <string>
#include <string_view>

// The tokens of a text lump, as the scanner of a port reads them.
class Script {
public:
    enum class Mode : std::uint8_t {
        // Hexen: ; starts a comment, and a token is cut at 63 letters.
        hexen,

        // ZDoom outside C mode: ; // and /* */ start comments, and { } | = stand alone.
        zdoom,

        // ZDoom in C mode, which LANGUAGE and a MAPINFO past its first brace use: ; and the other punctuation
        // stand alone, and only // and /* */ start comments.
        c,
    };

    explicit Script(const std::string_view text, const Mode mode = Mode::hexen) : _text(text), _mode(mode) {}

    // False at the end of the text.
    bool next();

    // A whole number as strtol reads it, so 0x and a leading zero pick the base. The cut to int matches the port
    // built for the same system.
    bool number(int &out);

    // The port compares C strings, so a NUL ends the token there.
    [[nodiscard]] bool is(std::string_view word) const;

    [[nodiscard]] const std::string &token() const { return _token; }

    void unget() { _again = true; }

    void mode(const Mode mode) { _mode = mode; }

private:
    bool skipToToken();

    [[nodiscard]] bool alone(char letter) const;

    [[nodiscard]] bool ends(char letter) const;

    std::string_view _text;
    std::string _token;
    size_t _at{0};
    Mode _mode;
    bool _again{false};
};

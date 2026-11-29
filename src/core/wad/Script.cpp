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

#include <cstdlib>

#include "ttk/system/Text.h"

#include "core/wad/Script.h"

using namespace ttk;

namespace {

// A longer Hexen token is cut there, and the rest of it is the next token.
constexpr size_t LONGEST_TOKEN = 63;

constexpr std::string_view ZDOOM_PUNCTUATION = "{}|=";
constexpr std::string_view C_PUNCTUATION = "{}|=/`~!@#$%^&*()[]\\?-+;:<>,.";

// The port compares a plain char. On x86, where it mostly runs, char is signed, so bytes from 128 up are blank.
// Every build here reads them that way.
bool blank(const char letter) {
    return static_cast<signed char>(letter) <= ' ';
}

}

bool Script::next() {
    if (_again) {
        _again = false;

        return true;
    }

    if (!skipToToken()) {
        return false;
    }

    _token.clear();

    const auto full = [this] { return _mode == Mode::hexen && _token.size() == LONGEST_TOKEN; };

    if (_text[_at] == '"') {
        ++_at;

        while (_at < _text.size() && _text[_at] != '"') {
            _token += _text[_at++];

            if (full()) {
                break;
            }
        }

        ++_at;
    } else if (alone(_text[_at])) {
        _token += _text[_at++];
    } else {
        do {
            _token += _text[_at++];
        } while (_at < _text.size() && !blank(_text[_at]) && !ends(_text[_at]) && !full());
    }

    return true;
}

bool Script::number(int &out) {
    if (!next()) {
        return false;
    }

    char *stop = nullptr;
    const long value = std::strtol(_token.c_str(), &stop, 0);

    out = static_cast<int>(value);

    return *stop == '\0';
}

bool Script::is(const std::string_view word) const {
    return Text::iequals(std::string_view(_token).substr(0, _token.find('\0')), word);
}

bool Script::skipToToken() {
    while (true) {
        while (_at < _text.size() && blank(_text[_at])) {
            ++_at;
        }

        if (_at >= _text.size()) {
            return false;
        }

        const std::string_view rest = _text.substr(_at);
        const bool hexen = _mode == Mode::hexen;

        if (!hexen && rest.starts_with("/*")) {
            const size_t close = rest.find("*/", 2);

            if (close == std::string_view::npos) {
                return false;
            }

            _at += close + 2;
        } else if ((!hexen && rest.starts_with("//")) || (_mode != Mode::c && rest.front() == ';')) {
            const size_t line = rest.find('\n');

            if (line == std::string_view::npos) {
                return false;
            }

            _at += line + 1;
        } else {
            return true;
        }
    }
}

bool Script::alone(const char letter) const {
    switch (_mode) {
        case Mode::hexen:
            return false;
        case Mode::zdoom:
            return ZDOOM_PUNCTUATION.contains(letter);
        case Mode::c:
            return C_PUNCTUATION.contains(letter);
    }

    return false;
}

bool Script::ends(const char letter) const {
    return _mode == Mode::hexen ? letter == ';' : letter == '"' || letter == ';' || alone(letter);
}

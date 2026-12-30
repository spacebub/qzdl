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

#include <cmath>
#include <cstddef>
#include <initializer_list>

#include "gui/draw/Mark.h"

namespace Embedded {

extern const unsigned char mark128[];
extern const std::size_t mark128Size;
extern const unsigned char mark256[];
extern const std::size_t mark256Size;

}

namespace {

BLImage decode(const unsigned char *data, const std::size_t size) {
    BLImage image;

    image.read_from_data(data, size);

    return image;
}

void outline(BLPath &path, const std::initializer_list<BLPoint> corners) {
    path.move_to(*corners.begin());

    for (const BLPoint *corner = corners.begin() + 1; corner != corners.end(); ++corner) {
        path.line_to(*corner);
    }

    path.close();
}

// Straight on the left, a half circle on the right.
void bow(BLPath &path, const double left, const double top, const double bottom) {
    const double radius = (bottom - top) / 2.0;

    path.move_to(left, top);
    path.line_to(314.0, top);
    path.elliptic_arc_to(BLPoint{radius, radius}, 0.0, false, true, BLPoint{314.0, bottom});
    path.line_to(left, bottom);
    path.close();
}

BLPath letters() {
    BLPath path;

    outline(path,
            {{0, 0}, {200, 0}, {200, 62}, {92, 168}, {200, 168}, {200, 230}, {0, 230}, {0, 168}, {108, 62}, {0, 62}});
    bow(path, 226.0, 0.0, 230.0);
    bow(path, 288.0, 62.0, 168.0);
    outline(path, {{455, 0}, {517, 0}, {517, 168}, {620, 168}, {620, 230}, {455, 230}});

    return path;
}

BLPath four() {
    BLPath path;

    outline(path, {{784, 0}, {846, 0}, {846, 230}, {784, 230}, {784, 186}, {646, 186}, {646, 130}});
    outline(path, {{722, 130}, {784, 130}, {784, 72}});

    return path;
}

BLGradient ember() {
    BLGradient tone(BLLinearGradientValues(0.0, 230.0, 620.0, 0.0));

    tone.add_stop(0.0, BLRgba32(0xffc8330c));
    tone.add_stop(0.45, BLRgba32(0xffec6414));
    tone.add_stop(1.0, BLRgba32(0xffff9422));

    return tone;
}

BLGradient steel(const bool dark) {
    BLGradient tone(BLLinearGradientValues(666.0, 0.0, 816.0, 230.0));

    tone.add_stop(0.0, BLRgba32(dark ? 0xfffbfcff : 0xff6d7f9e));
    tone.add_stop(0.3, BLRgba32(dark ? 0xffdbe4f3 : 0xff566784));
    tone.add_stop(0.52, BLRgba32(dark ? 0xff94a6c3 : 0xff2c374c));
    tone.add_stop(0.56, BLRgba32(dark ? 0xffe2eaf7 : 0xff62738f));
    tone.add_stop(1.0, BLRgba32(dark ? 0xff94a6c3 : 0xff36435a));

    return tone;
}

}

BLImage Mark::wordmark(const int tall, const bool dark) {
    BLImage image;

    if (image.create(static_cast<int>(std::ceil(tall * WORDMARK_ASPECT)), tall, BL_FORMAT_PRGB32) != BL_SUCCESS) {
        return image;
    }

    BLContext into(image);

    into.clear_all();
    into.scale(tall / 230.0);
    into.set_fill_rule(BL_FILL_RULE_EVEN_ODD);
    into.fill_path(letters(), ember());
    into.fill_path(four(), steel(dark));

    return image;
}

const BLImage &Mark::of(const int side) {
    static const BLImage small = decode(Embedded::mark128, Embedded::mark128Size);
    static const BLImage large = decode(Embedded::mark256, Embedded::mark256Size);

    return side > 128 ? large : small;
}

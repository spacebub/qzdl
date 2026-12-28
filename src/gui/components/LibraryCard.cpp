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
#include <cmath>
#include <memory>
#include <numbers>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Paint.h"
#include "ttk/draw/Pixels.h"
#include "ttk/draw/Theme.h"
#include "ttk/draw/Typeface.h"
#include "ttk/toolkit/Root.h"
#include "ttk/toolkit/controls/StatusIndicator.h"
#include "ttk/toolkit/overlays/Menu.h"

#include "gui/components/LibraryCard.h"
#include "gui/components/Tones.h"
#include "gui/draw/Cards.h"
#include "gui/draw/Mark.h"

using namespace ttk;

namespace {

constexpr double ART = Cards::art;

// The card's own shadow, near and thin: a wider one reads as a cloud under the card
// rather than an edge to it.
constexpr double BLUR_REST = 4.0;
constexpr double BLUR_LIT = 10.0;
constexpr double DROP_REST = 2.0;
constexpr double DROP_LIT = 6.0;
constexpr double CAST = 1.0;

// How far inside the edge of the shadow the face is sure to cover it: the drop, the turn and the rounded corners.
constexpr double COVERED = 20.0;

// How far a hovered card lifts, and how far a pressed one gives.
constexpr double LIFT = 3.0;
constexpr double PUSH = 1.0;

// How far the card turns to meet the pointer, and how far the eye is from it.
constexpr double TILT = 6.0 * std::numbers::pi / 180.0;
constexpr double EYE = 800.0;

// How long the turn takes to close most of the gap to the pointer.
constexpr double FOLLOW = 0.05;

constexpr double BEAT = ttk::StatusIndicator::BEAT;

// The smallest rectangle around both. An empty one adds nothing.
// Whether both handles hold the same picture, which a held copy keeps where it is.
bool samePixels(const BLImage &one, const BLImage &two) {
    BLImageData first{};
    BLImageData second{};

    return (one.get_data(&first) == BL_SUCCESS ? first.pixel_data : nullptr)
           == (two.get_data(&second) == BL_SUCCESS ? second.pixel_data : nullptr);
}

// The transform to window pixels while the context is on the grid of a scaled display, else the identity.
BLMatrix2D gridOf(BLContext &context) {
    return Pixels::Window(context).transform();
}

// The whole pixels of `grid` that `area` covers, and `pad` more on every side.
BLRectI sheetOf(const BLMatrix2D &grid, const BLRect &area, const int pad) {
    const BLPoint at = grid.map_point(area.x, area.y);

    return BLRectI{static_cast<int>(std::floor(at.x)) - pad,
                   static_cast<int>(std::floor(at.y)) - pad,
                   static_cast<int>(std::ceil(area.w * grid.m00)) + 1 + (pad * 2),
                   static_cast<int>(std::ceil(area.h * grid.m11)) + 1 + (pad * 2)};
}

// The light that follows the pointer at full strength, centred on the corner its
// middle four pixels share.
struct Glow {
    BLImage image;
    BLPattern fill;
};

// One per reach, to a quarter pixel, so every card on a shelf shares it. A resize
// walks through a reach a frame, so the cache is emptied past a few.
const Glow &glowOf(const double reach) {
    static std::unordered_map<int, Glow> kept;
    static const Glow none;

    const int key = static_cast<int>(std::lround(reach * 4.0));

    if (const auto found = kept.find(key); found != kept.end()) {
        return found->second;
    }

    if (kept.size() >= 8) {
        kept.clear();
    }

    const double radius = key / 4.0;

    // Clear from 0.72 of the reach, and a pixel past it: the pattern pads out with its rim.
    const int half = static_cast<int>(std::ceil(radius * 0.72)) + 1;

    Glow made;

    if (made.image.create(half * 2, half * 2, BL_FORMAT_PRGB32) != BL_SUCCESS) {
        return none;
    }

    const auto middle = static_cast<double>(half);

    BLGradient light(BLRadialGradientValues{middle, middle, middle, middle, radius});

    light.add_stop(0.0, Theme::alpha(BLRgba32(0xffffffff), 0.11));
    light.add_stop(0.4, Theme::alpha(BLRgba32(0xffffffff), 0.04));
    light.add_stop(0.72, BLRgba32(0x00ffffff));

    BLContext into(made.image);

    into.set_comp_op(BL_COMP_OP_SRC_COPY);
    into.fill_all(light);
    into.end();

    made.fill.set_image(made.image);
    made.fill.set_extend_mode(BL_EXTEND_MODE_PAD);

    return kept.emplace(key, std::move(made)).first->second;
}

// The glow with its top left at `at`, inside `card` rounded by `radius`. Blitted where
// the face is square, and filled through its outline only in the corners it reaches.
void shine(BLContext &into, const Glow &glow, const BLPointI at, const BLRect &card, const double radius) {
    const int side = glow.image.width();
    const auto round = static_cast<int>(radius);
    const auto left = static_cast<int>(std::lround(card.x));
    const auto top = static_cast<int>(std::lround(card.y));
    const auto right = static_cast<int>(std::lround(card.x + card.w));
    const auto bottom = static_cast<int>(std::lround(card.y + card.h));

    const auto blit = [&](const BLRectI &part) {
        const int x0 = std::max(part.x, at.x);
        const int y0 = std::max(part.y, at.y);
        const int x1 = std::min(part.x + part.w, at.x + side);
        const int y1 = std::min(part.y + part.h, at.y + side);

        if (x1 > x0 && y1 > y0) {
            into.blit_image(BLPointI{x0, y0}, glow.image, BLRectI{x0 - at.x, y0 - at.y, x1 - x0, y1 - y0});
        }
    };

    blit(BLRectI{left + round, top, right - left - (round * 2), bottom - top});
    blit(BLRectI{left, top + round, round, bottom - top - (round * 2)});
    blit(BLRectI{right - round, top + round, round, bottom - top - (round * 2)});

    const BLPointI corners[] = {
            {left, top},
            {right - round, top},
            {left, bottom - round},
            {right - round, bottom - round},
    };

    for (const BLPointI &corner : corners) {
        if (corner.x + round <= at.x || corner.x >= at.x + side || corner.y + round <= at.y
            || corner.y >= at.y + side) {
            continue;
        }

        into.save();
        into.clip_to_rect(BLRectI{corner.x, corner.y, round, round});
        into.translate(at.x, at.y);
        into.fill_round_rect(BLRect{card.x - at.x, card.y - at.y, card.w, card.h}, radius, radius, glow.fill);
        into.restore();
    }
}

}

namespace components {

LibraryCard::LibraryCard() {
    _takesPointer = true;
    cursor = Cursor::Pointer;
}

Cursor LibraryCard::cursor_at(double /*x*/, double /*y*/) const {
    return _dragging ? Cursor::Grabbing : Cursor::Pointer;
}

BLRect LibraryCard::spread(const BLRect &box) {
    // The widest the card ever gets: the rise is a scale, and a spread that shrank
    // with it would stop covering the shadow the frame before drew.
    const double out = Paint::bleed(BLUR_LIT) + (box.w * 0.03);

    return BLRect{box.x - out, box.y - out, box.w + (out * 2.0), box.h + (out * 2.0) + DROP_LIT};
}

BLRect LibraryCard::drawn() const {
    const BLRect area =
            spread(BLRect{_box.x + carryX + _slideX.value(), _box.y + carryY + _slideY.value(), _box.w, _box.h});

    // Past where the still sheet reaches, which is cut to whole pixels and so can
    // stand two either way: a rectangle short of the blit is a border nothing
    // repaints and a card culled off a region it would draw into.
    return BLRect{area.x - 2.0, area.y - 2.0, area.w + 4.0, area.h + 4.0};
}

BLRect LibraryCard::face() const {
    // The rise is a lift, not a scale, and it lands on whole pixels of the window: a scaled or fractionally placed
    // face has everything under it resampled, which is most of what a hover would cost.
    const double lift = ttk::Pixels::nearest((_rise.value() * LIFT) - (_press.value() * PUSH));

    return BLRect{ttk::Pixels::nearest(_box.x + carryX + _slideX.value()),
                  ttk::Pixels::nearest(_box.y + carryY + _slideY.value()) - lift,
                  _box.w,
                  _box.h};
}

void LibraryCard::slideFrom(const double x, const double y, const double now) {
    _slideX.set(static_cast<float>(x));
    _slideY.set(static_cast<float>(y));

    _slideX.run(0.0F, now, Cards::settling, Anim::Curve::CubicOut);
    _slideY.run(0.0F, now, Cards::settling, Anim::Curve::CubicOut);

    wake();
}

BLRect LibraryCard::artBox() const {
    const BLRect card = face();

    return BLRect{card.x, card.y, card.w, ART * (card.h / _box.h)};
}

BLRect LibraryCard::playBox() const {
    const BLRect art = artBox();

    return BLRect{art.x + ((art.w - 48.0) / 2.0), art.y + ((art.h - 48.0) / 2.0), 48.0, 48.0};
}

BLRect LibraryCard::moreBox() const {
    const BLRect card = face();

    return BLRect{card.x + card.w - 36.0, card.y + card.h - 36.0, 26.0, 26.0};
}

BLRect LibraryCard::metaBox() const {
    const BLRect card = face();
    const BLRect art = artBox();

    return BLRect{card.x + 14.0, art.y + art.h + 12.0, card.w - 28.0, 44.0};
}

BLRect LibraryCard::badgeRow() const {
    const BLRect card = face();

    return BLRect{card.x + 14.0, card.y + card.h - 34.0, card.w - 14.0 - 44.0, 22.0};
}

LibraryCard::Pop LibraryCard::popped(const BLRect &box) const {
    const double shown = _play.value() * (playable ? 1.0 : 0.0);

    // Grows out of its middle as it fades in, and goes back the same way.
    const double grown = shown * (1.0 - (_press.value() * 0.06));

    // Grows from the play's rim, since the play covers anything smaller.
    return Pop{.shown = shown, .grown = grown, .halo = box.w * grown * (1.0 + (0.7 * _badge.value())) / 2.0};
}

BLRect LibraryCard::popBox() const {
    const BLRect box = playBox();
    const Pop pop = popped(box);

    if (pop.shown <= 0.01) {
        return {};
    }

    return BLRect{box.x + (box.w / 2.0) - pop.halo, box.y + (box.h / 2.0) - pop.halo, pop.halo * 2.0, pop.halo * 2.0};
}

BLPoint LibraryCard::pillAt() const {
    const BLRect art = artBox();

    return BLPoint{art.x + 10.0, art.y + 10.0};
}

LibraryCard::Pose LibraryCard::pose() const {
    if (std::abs(_tiltX) >= 0.01 || std::abs(_tiltY) >= 0.01) {
        return Pose::Turned;
    }

    if (_rise.value() > 0.0 || _press.value() > 0.0 || _play.value() > 0.0 || _badgeRow.open() > 0.0) {
        return Pose::Flat;
    }

    return Pose::Still;
}

bool LibraryCard::resting() const {
    return !hovered() && !_dragging && pose() == Pose::Still && !sliding() && !_rise.live() && !_press.live()
           && !_play.live() && !_badge.live() && !_badgeRow.live() && !StatusIndicator::beats(statusOf(status));
}

BLRect LibraryCard::onScreen(const BLRect &part) const {
    if (part.w <= 0.0 || part.h <= 0.0) {
        return {};
    }

    // Antialiasing reaches a pixel past a shape's edge.
    const BLRect edge{part.x - 1.0, part.y - 1.0, part.w + 2.0, part.h + 2.0};

    if (pose() != Pose::Turned) {
        return edge;
    }

    // A turned pixel blends the texels either side of where it lands, and the
    // warp walks its rows in floats.
    const Warp::Map map = turning(face(), BLMatrix2D::make_identity());
    const BLPoint corners[] = {
            map.apply(BLPoint{edge.x - 1.0, edge.y - 1.0}),
            map.apply(BLPoint{edge.x + edge.w + 1.0, edge.y - 1.0}),
            map.apply(BLPoint{edge.x - 1.0, edge.y + edge.h + 1.0}),
            map.apply(BLPoint{edge.x + edge.w + 1.0, edge.y + edge.h + 1.0}),
    };

    double left = corners[0].x;
    double top = corners[0].y;
    double right = corners[0].x;
    double bottom = corners[0].y;

    for (const BLPoint &corner : corners) {
        left = std::min(left, corner.x);
        top = std::min(top, corner.y);
        right = std::max(right, corner.x);
        bottom = std::max(bottom, corner.y);
    }

    return BLRect{left - 2.0, top - 2.0, right - left + 4.0, bottom - top + 4.0};
}

namespace {

struct SpriteKey {
    BLImage shot;
    int wide;
    int tall;
    double scale;
    bool playable;
    bool captioned;

    [[nodiscard]] bool same(const SpriteKey &other) const {
        return wide == other.wide && tall == other.tall && scale == other.scale && playable == other.playable
               && captioned == other.captioned && samePixels(shot, other.shot);
    }
};

// Held weakly, so a set lives only as long as a card shows it.
std::vector<std::pair<SpriteKey, std::weak_ptr<const CardSprites>>> &spriteCache() {
    static std::vector<std::pair<SpriteKey, std::weak_ptr<const CardSprites>>> cache;

    return cache;
}

// The picture scaled to fill the sprite and cropped evenly.
bool coverWith(const BLImage &shot, BLImage &sprite) {
    const double scale = std::max(static_cast<double>(sprite.width()) / shot.width(),
                                  static_cast<double>(sprite.height()) / shot.height());
    const double left = (sprite.width() - (shot.width() * scale)) / 2.0;
    const double top = (sprite.height() - (shot.height() * scale)) / 2.0;
    const Warp::Map map{{{scale, 0.0, left}, {0.0, scale, top}, {0.0, 0.0, 1.0}}};

    return Warp::render(shot, BLPointI{0, 0}, map, BLRectI{0, 0, sprite.width(), sprite.height()}, true, sprite);
}

// What shows where there is no art, or through art that is not opaque.
void paintGround(BLContext &into, const BLRect &whole) {
    BLGradient down = Paint::down(whole);

    down.add_stop(0.0, Cards::artTop);
    down.add_stop(0.55, Cards::artMiddle);
    down.add_stop(1.0, Cards::artBottom);

    into.fill_rect(whole, down);

    // The sheen off the left edge.
    BLGradient sheen(BLLinearGradientValues{0.0, 0.0, whole.w, 0.0});

    sheen.add_stop(0.0, BLRgba32(0x0effffff));
    sheen.add_stop(0.7, BLRgba32(0x00ffffff));

    into.fill_rect(whole, sheen);
}

std::shared_ptr<CardSprites> drawSprites(const SpriteKey &key) {
    const BLImage &shot = key.shot;
    const int wide = key.wide;
    const int tall = key.tall;
    const bool captioned = key.captioned;
    const bool drawn = !shot.is_empty();
    const auto columns = static_cast<int>(std::lround(wide * key.scale));
    const auto rows = static_cast<int>(std::lround(tall * key.scale));
    auto made = std::make_shared<CardSprites>();

    if (made->rest.create(columns, rows, BL_FORMAT_XRGB32) != BL_SUCCESS) {
        return nullptr;
    }

    // Drawn in logical units over the window pixels the card covers.
    const BLRect whole{0.0, 0.0, static_cast<double>(wide), static_cast<double>(tall)};
    const BLMatrix2D fit = BLMatrix2D::make_scaling(columns / whole.w, rows / whole.h);

    // Opaque art covers the ground, so it is laid alone.
    const bool covered = shot.format() == BL_FORMAT_XRGB32 && coverWith(shot, made->rest);

    BLContext into(made->rest);

    into.set_transform(fit);

    if (!covered) {
        paintGround(into, whole);
        Paint::cover(into, whole, shot);
    }

    if (!drawn) {
        // The mark, where there is no title screen.
        const BLImage &mark = Mark::of(256);

        const double side = std::min(whole.h * 0.44, 64.0);
        const double lift = captioned ? -9.0 : 0.0;

        if (!mark.is_empty()) {
            into.set_global_alpha(0.72);
            into.blit_image(BLRect{(whole.w - side) / 2.0, ((whole.h - side) / 2.0) + lift, side, side}, mark);
            into.set_global_alpha(1.0);
        }
    }

    if (captioned && drawn) {
        const BLRect scrim{0.0, whole.h - 46.0, whole.w, 46.0};
        BLGradient veil = Paint::down(scrim);

        veil.add_stop(0.0, BLRgba32(0x00000000));
        veil.add_stop(1.0, BLRgba32(0xb3000000));

        into.fill_rect(scrim, veil);
    }

    // The hairline along the top.
    into.fill_rect(BLRect{Theme::radius, 0.0, whole.w - (Theme::radius * 2.0), 1.0}, BLRgba32(0x14ffffff));

    into.end();

    return made;
}

// The art of a card under the pointer: an ember, and the dim under the play badge where there is one. Drawn over the
// art at rest when a card first shows it, since most never do.
const BLImage &litOf(const CardSprites &sprites, const bool playable) {
    const int columns = sprites.rest.width();
    const int rows = sprites.rest.height();

    if (!sprites.lit.is_empty() || sprites.lit.create(columns, rows, BL_FORMAT_XRGB32) != BL_SUCCESS) {
        return sprites.lit;
    }

    BLContext into(sprites.lit);

    into.set_comp_op(BL_COMP_OP_SRC_COPY);
    into.blit_image(BLPointI{0, 0}, sprites.rest);
    into.set_comp_op(BL_COMP_OP_SRC_OVER);

    const BLPoint middle{columns * 0.3, rows * 1.05};
    BLGradient ember(BLRadialGradientValues{middle.x, middle.y, middle.x, middle.y, std::max(columns, rows) * 0.95});

    ember.add_stop(0.0, Theme::alpha(Cards::ember, 0.38));
    ember.add_stop(0.45, Theme::alpha(Cards::ember, 0.12));
    ember.add_stop(1.0, Theme::alpha(Cards::ember, 0.0));

    into.fill_all(ember);

    if (playable) {
        into.fill_all(Theme::alpha(Cards::artBottom, 0.35));
    }

    into.end();

    return sprites.lit;
}

std::shared_ptr<const CardSprites> spritesFor(SpriteKey key) {
    auto &cache = spriteCache();

    for (const auto &[held, sprites] : cache) {
        if (held.same(key)) {
            if (std::shared_ptr<const CardSprites> live = sprites.lock()) {
                return live;
            }
        }
    }

    std::erase_if(cache, [](const auto &entry) { return entry.second.expired(); });

    std::shared_ptr<const CardSprites> made = drawSprites(key);

    if (made != nullptr) {
        cache.emplace_back(std::move(key), made);
    }

    return made;
}

}

void LibraryCard::readyArt() {
    // The size at rest: the rise lifts the card and never scales it.
    const int wide = static_cast<int>(std::lround(_box.w));
    const int tall = static_cast<int>(std::lround(ART));

    if (wide <= 0 || tall <= 0) {
        return;
    }

    const BLImage shot = artwork ? artwork(artKey) : BLImage();
    const double scale = Pixels::scale();

    if (_sprites != nullptr && _groundWide == wide && _groundTall == tall && _groundScale == scale
        && _groundArt == artKey && samePixels(_groundShot, shot) && _groundPlayable == playable
        && _groundCaptioned == !caption.empty()) {
        return;
    }

    ++_grounds;
    _groundWide = wide;
    _groundTall = tall;
    _groundScale = scale;
    _groundArt = artKey;
    _groundShot = shot;
    _groundPlayable = playable;
    _groundCaptioned = !caption.empty();
    _drawn = !shot.is_empty();

    // A pattern holding a sprite would pin a set no other card shows.
    _restFill.reset();
    _litFill.reset();

    _sprites = spritesFor(SpriteKey{
            .shot = shot,
            .wide = wide,
            .tall = tall,
            .scale = scale,
            .playable = playable,
            .captioned = !caption.empty(),
    });
}

void LibraryCard::paintArt(const Painter &painter, const BLRect &box) {
    if (_sprites == nullptr || box.w <= 0.0 || box.h <= 0.0) {
        return;
    }

    const double lit = _rise.value();

    // The art is drawn as a pattern under the face's own outline rather than cut
    // out of a sprite: a mask leaves whatever the face painted showing through the
    // corner it chipped away, and it has to be the ground behind the card there.
    {
        BLContext &into = painter.context();
        const Pixels::Window window(into);
        const BLRect place = window.box(box);
        const double radius = Theme::radius * window.factor();

        _shape.clear();
        _shape.move_to(place.x, place.y + place.h);
        _shape.line_to(place.x, place.y + radius);
        _shape.arc_quadrant_to(place.x, place.y, place.x + radius, place.y);
        _shape.line_to(place.x + place.w - radius, place.y);
        _shape.arc_quadrant_to(place.x + place.w, place.y, place.x + place.w, place.y + radius);
        _shape.line_to(place.x + place.w, place.y + place.h);
        _shape.close();

        BLMatrix2D at = BLMatrix2D::make_translation(place.x, place.y);

        at.scale(place.w / _sprites->rest.width(), place.h / _sprites->rest.height());

        _restFill.set_image(_sprites->rest);
        _restFill.set_extend_mode(BL_EXTEND_MODE_PAD);
        _restFill.set_transform(at);

        into.fill_path(_shape, _restFill);

        if (lit > 0.0) {
            _litFill.set_image(litOf(*_sprites, _groundPlayable));
            _litFill.set_extend_mode(BL_EXTEND_MODE_PAD);
            _litFill.set_transform(at);

            into.set_global_alpha(lit);
            into.fill_path(_shape, _litFill);
            into.set_global_alpha(1.0);
        }
    }

    // The art is dark in both shades.
    // Hung off the card's middle, which the rise scales about, so it holds still.
    if (!caption.empty()) {
        const BLFont &small = painter.font(600, Theme::fontTiny);
        const std::string &said = painter.type().elide(small, caption, static_cast<float>(box.w - 24.0), 1.4F);
        const double taken = painter.type().width_tracked(small, said, 1.4F);
        const double line = painter.line_height(small);
        const double middle = face().y + (face().h / 2.0);

        painter.tracked(small,
                        BLPoint{box.x + ((box.w - taken) / 2.0), middle - (_box.h / 2.0) + ART - line - 14.0},
                        said,
                        Theme::alpha(_drawn ? Cards::artText : Cards::steel, _drawn ? 0.95 : 0.75),
                        1.4);
    }
}

void LibraryCard::paintPlay(const Painter &painter, const BLRect &box) {
    const Pop at = popped(box);
    const double shown = at.shown;

    if (shown <= 0.01) {
        return;
    }

    const double pop = at.grown;

    const BLPoint middle{box.x + (box.w / 2.0), box.y + (box.h / 2.0)};

    painter.circle(middle, at.halo, Theme::alpha(Cards::ember, 0.3 * shown * _badge.value()));

    const double side = box.w * pop;

    _sweep.set_values(BLLinearGradientValues{middle.x, middle.y + (side / 2.0), middle.x, middle.y - (side / 2.0)});

    // New stops drop the colour table the gradient keeps, so they are only set when they move.
    if (shown != _sweepShown) {
        _sweepShown = shown;

        _sweep.reset_stops();
        _sweep.add_stop(0.0, Theme::alpha(Cards::ember, shown));
        _sweep.add_stop(1.0, Theme::alpha(Cards::emberHigh, shown));
    }

    painter.context().fill_circle(middle.x, middle.y, side / 2.0, _sweep);
    painter.context().set_stroke_width(1.0);
    painter.context().stroke_circle(
            middle.x, middle.y, (side / 2.0) - 0.5, Theme::alpha(BLRgba32(0xffffffff), 0.28 * shown));

    const auto weight = static_cast<float>(1.5 * pop);
    const double glyph = Glyphs::span(weight);

    Glyphs::draw(painter.context(),
                 Glyphs::Glyph::Play,
                 BLPoint{middle.x - (glyph / 2.0) + (2.0 * pop), middle.y - (glyph / 2.0)},
                 weight,
                 Theme::alpha(Cards::artEdge, shown));
}

void LibraryCard::paintState(const Painter &painter) {
    if (status == State::RunState::None) {
        return;
    }

    const StatusIndicator::Status shown = statusOf(status);

    _statePill = StatusIndicator::render(painter, pillAt(), shown, _dim);
}

void LibraryCard::dropSheet() {
    if (_still.is_empty()) {
        return;
    }

    _still.reset();
    _stillMark = Still{};
}

// The sprites stay alive while another card shows the same art.
void LibraryCard::dropArt() {
    dropSheet();

    _restFill.reset();
    _litFill.reset();
    _sprites.reset();
}

void LibraryCard::setStatus(const State::RunState state, std::string reason) {
    const bool moved = state != status || reason != statusReason;

    status = state;
    statusReason = std::move(reason);

    hint = state == State::RunState::None
                   ? std::string()
                   : StatusIndicator::say_of(statusOf(state), statusReason) + " Click to see what it printed.";

    if (moved && root() != nullptr) {
        wake();

        // The pill is all a status draws: the one standing, and the one it becomes.
        const BLPoint at = pillAt();

        invalidate(onScreen(_statePill));
        invalidate(onScreen(BLRect{
                at.x, at.y, StatusIndicator::width_of(root()->type(), statusOf(state)), StatusIndicator::HEIGHT}));
    }
}

void LibraryCard::paintMeta(const Painter &painter, const BLRect &box) const {
    const Theme::Palette &palette = Theme::palette();
    const BLFont &heading = painter.font(palette.headingWeight, Theme::fontMedium);

    double y = box.y;

    painter.label(
            heading, BLRect{box.x, y, box.w - 26.0, painter.line_height(heading)}, Align::Start, title, palette.text);

    y += painter.line_height(heading) + 2.0;

    if (!subtitle.empty()) {
        const BLFont &small = painter.font(400, Theme::fontSmall);

        painter.label(
                small, BLRect{box.x, y, box.w, painter.line_height(small)}, Align::Start, subtitle, palette.faint);
    }
}

void LibraryCard::paintBadges(const Painter &painter, const BLRect &row) {
    _badgeRow.paint(painter, row, face(), badges);
    _badgeRow.paintFan(painter, badges);
}

void LibraryCard::paint(const Painter &painter) {
    readyArt();

    const BLRect card = face();
    const Pose laid = pose();

    if (laid == Pose::Still) {
        paintStill(painter, card);

        return;
    }

    paintShadow(painter, card);

    if (laid == Pose::Turned) {
        paintTurned(painter, card);
    } else {
        paintFace(painter, card);
    }
}

void LibraryCard::paintShadow(const Painter &painter, const BLRect &card) const {
    const double lit = _rise.value();
    const double blur = std::round((BLUR_REST + ((BLUR_LIT - BLUR_REST) * lit)) / 2.0) * 2.0;
    const double drop = DROP_REST + ((DROP_LIT - DROP_REST) * lit);

    BLContext &into = painter.context();
    const Pixels::Window window(into);
    const double scale = window.factor();

    const BLImage &cast = Paint::shadow(static_cast<int>(std::lround(_box.w * scale)),
                                        static_cast<int>(std::lround(_box.h * scale)),
                                        Theme::radius * scale,
                                        blur * scale,
                                        Theme::alpha(Theme::palette().shadow, CAST));

    if (cast.is_empty()) {
        return;
    }

    const auto out = static_cast<int>(Paint::bleed(blur * scale));
    const BLPoint at = window.point(BLPoint{card.x, card.y + std::round(drop)});
    const int left = static_cast<int>(std::lround(at.x)) - out;
    const int top = static_cast<int>(std::lround(at.y)) - out;

    // The opaque face covers the middle, also when the card is turned, so only the rim is laid.
    const int rim = out + static_cast<int>(std::ceil(COVERED * scale));
    const int wide = cast.width();
    const int tall = cast.height();

    const auto lay = [&](const BLRectI &part) { into.blit_image(BLPointI{left + part.x, top + part.y}, cast, part); };

    lay(BLRectI{0, 0, wide, rim});
    lay(BLRectI{0, tall - rim, wide, rim});
    lay(BLRectI{0, rim, rim, tall - (rim * 2)});
    lay(BLRectI{wide - rim, rim, rim, tall - (rim * 2)});
}

LibraryCard::Still LibraryCard::stillOf(const BLRectI &sheet) const {
    return Still{
            .title = title,
            .subtitle = subtitle,
            .caption = caption,
            .statusReason = statusReason,
            .primary = primary,
            .badges = badges,
            .status = status,
            .ground = _grounds,
            .wide = sheet.w,
            .tall = sheet.h,
            .playable = playable,
            .dim = _dim,
            .drawn = _drawn,
            .menu = !actions.empty(),
            .dark = Theme::palette().dark,
    };
}

bool LibraryCard::stillMatches(const Still &mark, const BLRectI &sheet) const {
    return mark.wide == sheet.w && mark.tall == sheet.h && mark.status == status && mark.primary == primary
           && mark.ground == _grounds && mark.playable == playable && mark.dim == _dim && mark.drawn == _drawn
           && mark.menu == !actions.empty() && mark.dark == Theme::palette().dark && mark.title == title
           && mark.subtitle == subtitle && mark.caption == caption && mark.statusReason == statusReason
           && mark.badges == badges;
}

void LibraryCard::refresh() const {
    if (artKey != _groundArt || !stillMatches(_stillMark, BLRectI{0, 0, _stillMark.wide, _stillMark.tall})) {
        invalidate();
    }
}

void LibraryCard::paintStill(const Painter &painter, const BLRect &card) {
    const BLMatrix2D grid = gridOf(painter.context());
    const BLRectI sheet = sheetOf(grid, spread(card), 0);

    if (!stillMatches(_stillMark, sheet) || _still.is_empty()) {
        if ((_still.width() != sheet.w || _still.height() != sheet.h)
            && _still.create(sheet.w, sheet.h, BL_FORMAT_PRGB32) != BL_SUCCESS) {
            paintShadow(painter, card);
            paintFace(painter, card);

            return;
        }

        BLContext into(_still);

        into.clear_all();

        const Painter &flat = sheetPainter(painter, into, grid, sheet);

        paintShadow(flat, card);
        paintFace(flat, card);

        into.end();

        _stillMark = stillOf(sheet);
        _stillAt = BLPoint{card.x, card.y};
    } else if (_stillAt.x != card.x || _stillAt.y != card.y) {
        // The pill and the badge mark were placed when the image was made. A
        // scroll since has moved the card under them.
        const double dx = card.x - _stillAt.x;
        const double dy = card.y - _stillAt.y;

        _statePill.x += dx;
        _statePill.y += dy;
        _badgeRow.shift(dx, dy);

        _stillAt = BLPoint{card.x, card.y};
    }

    // The face is opaque in either shade, so it is copied rather than blended,
    // from 4 units in where the rounding of its corners cannot reach.
    const BLPoint near = grid.map_point(card.x + 4.0, card.y + 4.0);
    const BLPoint far = grid.map_point(card.x + card.w - 4.0, card.y + card.h - 4.0);
    const int left = static_cast<int>(std::ceil(near.x)) - sheet.x;
    const int top = static_cast<int>(std::ceil(near.y)) - sheet.y;
    const int right = static_cast<int>(std::floor(far.x)) - sheet.x;
    const int bottom = static_cast<int>(std::floor(far.y)) - sheet.y;

    BLContext &into = painter.context();
    const Pixels::Window window(into);

    const auto lay = [&](const BLRectI &part) {
        into.blit_image(BLPointI{sheet.x + part.x, sheet.y + part.y}, _still, part);
    };

    if (left >= right || top >= bottom) {
        lay(BLRectI{0, 0, sheet.w, sheet.h});

        return;
    }

    into.set_comp_op(BL_COMP_OP_SRC_COPY);
    lay(BLRectI{left, top, right - left, bottom - top});
    into.set_comp_op(BL_COMP_OP_SRC_OVER);

    lay(BLRectI{0, 0, sheet.w, top});
    lay(BLRectI{0, bottom, sheet.w, sheet.h - bottom});
    lay(BLRectI{0, top, left, bottom - top});
    lay(BLRectI{right, top, sheet.w - right, bottom - top});
}

void LibraryCard::paintFace(const Painter &painter, const BLRect &card) {
    paintBody(painter, card);
    paintSheen(painter, card);
}

void LibraryCard::paintBody(const Painter &painter, const BLRect &card) {
    painter.round(card, Theme::radius, Theme::palette().surface);

    paintArt(painter, artBox());
    paintState(painter);
    paintPlay(painter, playBox());
    paintMeta(painter, metaBox());
    paintBadges(painter, badgeRow());
}

// What follows the pointer rather than the card: redrawn every frame of a hover,
// while the body under it holds still.
void LibraryCard::paintSheen(const Painter &painter, const BLRect &card) {
    const Theme::Palette &palette = Theme::palette();
    const double lit = _rise.value();

    // A light that follows the pointer, over everything but the badges. Its strength
    // goes with the lift, so the full light laid down at the lift is the same light.
    if (lit > 0.0) {
        BLContext &into = painter.context();
        const Pixels::Window window(into);
        const double scale = window.factor();

        if (const Glow &glow = glowOf(card.w * 0.62 * scale); !glow.image.is_empty()) {
            const int half = glow.image.width() / 2;
            const BLPoint at = window.point(BLPoint{_glowX, _glowY});

            into.set_global_alpha(lit);
            shine(into,
                  glow,
                  BLPointI{static_cast<int>(std::lround(at.x)) - half, static_cast<int>(std::lround(at.y)) - half},
                  window.box(card),
                  Theme::radius * scale);
            into.set_global_alpha(1.0);
        }
    }

    painter.outline(card, Theme::radius, 1.0, Theme::mix(palette.border, palette.borderStrong, lit));

    if (!actions.empty() && lit > 0.0) {
        const BLRect more = moreBox();

        if (_overMore) {
            painter.round(more, Theme::radiusSmall, Theme::alpha(palette.hover, lit));
        }

        const double side = Glyphs::span(1.2F);

        Glyphs::draw(painter.context(),
                     Glyphs::Glyph::Dots,
                     BLPoint{more.x + ((more.w - side) / 2.0), more.y + ((more.h - side) / 2.0)},
                     1.2F,
                     Theme::alpha(_overMore ? palette.text : palette.muted, lit));
    }
}

BLPoint LibraryCard::turned(const BLPoint at, const BLPoint middle) const {
    // The edge under the pointer comes forward: about the vertical axis for the
    // pointer's x, about the horizontal one for its y.
    const double beta = _tiltX * TILT;
    const double alpha = -_tiltY * TILT;

    const double u = at.x - middle.x;
    const double v = at.y - middle.y;

    const double x = u * std::cos(beta);
    const double z = -u * std::sin(beta);
    const double y = (v * std::cos(alpha)) - (z * std::sin(alpha));
    const double depth = (v * std::sin(alpha)) + (z * std::cos(alpha));
    const double near = EYE / (EYE + depth);

    return BLPoint{middle.x + (x * near), middle.y + (y * near)};
}

Warp::Map LibraryCard::turning(const BLRect &card, const BLMatrix2D &grid) const {
    const BLPoint middle = grid.map_point(card.x + (card.w / 2.0), card.y + (card.h / 2.0));
    const double eye = EYE * grid.m00;
    const double beta = _tiltX * TILT;
    const double alpha = -_tiltY * TILT;
    const double cb = std::cos(beta);
    const double sb = std::sin(beta);
    const double ca = std::cos(alpha);
    const double sa = std::sin(alpha);

    // turned() in homogeneous form, about the middle: the rotation and the
    // perspective divide as one matrix on (u, v, 1).
    Warp::Map map{{{eye * cb, 0.0, 0.0}, {eye * sb * sa, eye * ca, 0.0}, {-sb * ca, sa, eye}}};

    // The middle put back on the way out, which adds it to the divided rows, and
    // taken off on the way in, which folds it into the constant column.
    for (int column = 0; column < 3; ++column) {
        map.m[0][column] += middle.x * map.m[2][column];
        map.m[1][column] += middle.y * map.m[2][column];
    }

    for (auto &row : map.m) {
        row[2] -= (middle.x * row[0]) + (middle.y * row[1]);
    }

    return map;
}

const Painter &
LibraryCard::sheetPainter(const Painter &painter, BLContext &into, const BLMatrix2D &grid, const BLRectI &sheet) {
    if (!_sheetPainter || &_sheetPainter->type() != &painter.type()) {
        _sheetPainter.emplace(painter.type());
    }

    BLMatrix2D at = grid;

    at.m20 -= sheet.x;
    at.m21 -= sheet.y;
    into.set_transform(at);

    // The painter culls in logical units, against all the card can cast.
    _sheetPainter->aim(into, sheetOf(BLMatrix2D::make_identity(), spread(face()), 1));

    return *_sheetPainter;
}

void LibraryCard::keepBody(const Painter &painter, const BLRect &card, const BLMatrix2D &grid, const BLRectI &sheet) {
    const BLRectI whole{0, 0, sheet.w, sheet.h};

    if (_base.width() != sheet.w || _base.height() != sheet.h || card.x != _faceMark.x || card.y != _faceMark.y
        || !stillMatches(_faceMark.still, whole)) {
        if (_base.create(sheet.w, sheet.h, BL_FORMAT_PRGB32) != BL_SUCCESS) {
            BLContext into(_sheet);

            into.clear_all();

            paintFace(sheetPainter(painter, into, grid, sheet), card);

            into.end();

            return;
        }

        BLContext into(_base);

        into.clear_all();

        paintBody(sheetPainter(painter, into, grid, sheet), card);

        into.end();

        _faceMark = Face{
                .still = stillOf(whole),
                .x = card.x,
                .y = card.y,
        };
    }

    BLContext into(_sheet);

    into.set_comp_op(BL_COMP_OP_SRC_COPY);
    into.blit_image(BLPoint{0.0, 0.0}, _base);
    into.set_comp_op(BL_COMP_OP_SRC_OVER);

    paintSheen(sheetPainter(painter, into, grid, sheet), card);

    into.end();
}

void LibraryCard::paintTurned(const Painter &painter, const BLRect &card) {
    const BLMatrix2D grid = gridOf(painter.context());
    const BLRectI sheet = sheetOf(grid, card, 1);

    if ((_sheet.width() != sheet.w || _sheet.height() != sheet.h)
        && _sheet.create(sheet.w, sheet.h, BL_FORMAT_PRGB32) != BL_SUCCESS) {
        paintFace(painter, card);

        return;
    }

    // The body is the dear half of the sheet and only the glow moves once the card
    // has come to rest, so it is kept and the sheen laid over a copy of it. While
    // something is still settling the body changes anyway, and the copy would be
    // one more pass for nothing.
    const bool settling = _rise.live() || _play.live() || _press.live() || _badge.live() || _badgeRow.live();

    if (settling) {
        _base.reset();
        _faceMark = Face{};

        BLContext into(_sheet);

        into.clear_all();

        paintFace(sheetPainter(painter, into, grid, sheet), card);

        into.end();
    } else {
        keepBody(painter, card, grid, sheet);
    }

    const Warp::Map map = turning(card, grid);

    // The window pixels the turned sheet can reach, cut to what is being repainted.
    const BLPoint corners[] = {
            map.apply(BLPoint{static_cast<double>(sheet.x), static_cast<double>(sheet.y)}),
            map.apply(BLPoint{static_cast<double>(sheet.x + sheet.w), static_cast<double>(sheet.y)}),
            map.apply(BLPoint{static_cast<double>(sheet.x), static_cast<double>(sheet.y + sheet.h)}),
            map.apply(BLPoint{static_cast<double>(sheet.x + sheet.w), static_cast<double>(sheet.y + sheet.h)}),
    };

    double left = corners[0].x;
    double top = corners[0].y;
    double right = corners[0].x;
    double bottom = corners[0].y;

    for (const BLPoint &corner : corners) {
        left = std::min(left, corner.x);
        top = std::min(top, corner.y);
        right = std::max(right, corner.x);
        bottom = std::max(bottom, corner.y);
    }

    const BLRectI &clip = painter.clip();
    const BLPoint from = grid.map_point(clip.x, clip.y);
    const BLPoint to = grid.map_point(clip.x + clip.w, clip.y + clip.h);
    const int x0 = std::max(static_cast<int>(std::floor(from.x)), static_cast<int>(std::floor(left)) - 1);
    const int y0 = std::max(static_cast<int>(std::floor(from.y)), static_cast<int>(std::floor(top)) - 1);
    const int x1 = std::min(static_cast<int>(std::ceil(to.x)), static_cast<int>(std::ceil(right)) + 1);
    const int y1 = std::min(static_cast<int>(std::ceil(to.y)), static_cast<int>(std::ceil(bottom)) + 1);

    if (x1 <= x0 || y1 <= y0) {
        return;
    }

    const BLRectI area{x0, y0, x1 - x0, y1 - y0};

    // Resampling is the dear part. A card on its way back down gets the cheap kind.
    if (!Warp::render(_sheet, BLPointI{sheet.x, sheet.y}, map, area, hovered(), _warped)) {
        paintFace(painter, card);

        return;
    }

    const Pixels::Window window(painter.context());

    painter.context().blit_image(BLPointI{area.x, area.y}, _warped, BLRectI{0, 0, area.w, area.h});
}

bool LibraryCard::press(const Pointer &at) {
    _armed = true;
    _dragging = false;
    _pressX = at.x;
    _pressY = at.y;

    _press.run(1.0F, now(), 0.17, Anim::Curve::CubicOut);
    wake();

    return true;
}

void LibraryCard::drag(const Pointer &at) {
    _glowX = at.x;
    _glowY = at.y;

    if (!draggable || !_armed) {
        return;
    }

    if (!_dragging) {
        if (std::abs(at.x - _pressX) < Cards::dragSlack && std::abs(at.y - _pressY) < Cards::dragSlack) {
            return;
        }

        _dragging = true;

        if (dragStarted) {
            dragStarted(_pressX, _pressY);
        }
    }

    if (dragMoved) {
        dragMoved(at.x, at.y);
    }
}

void LibraryCard::release(const Pointer &at) {
    _press.run(0.0F, now(), 0.17, Anim::Curve::CubicOut);
    wake();

    const bool carried = _dragging;

    _armed = false;
    _dragging = false;

    if (carried) {
        if (dragEnded) {
            dragEnded();
        }

        return;
    }

    if (!holds(at.x, at.y)) {
        return;
    }

    if (!actions.empty() && moreBox().x <= at.x && at.x < moreBox().x + moreBox().w && at.y >= moreBox().y
        && at.y < moreBox().y + moreBox().h) {
        showMenu();

        return;
    }

    if (status != State::RunState::None && _statePill.w > 0.0 && at.x >= _statePill.x
        && at.x < _statePill.x + _statePill.w && at.y >= _statePill.y && at.y < _statePill.y + _statePill.h
        && logRequested) {
        logRequested();

        return;
    }

    if (playable && _rise.value() > 0.0) {
        const BLRect play = playBox();

        if (at.x >= play.x && at.x < play.x + play.w && at.y >= play.y && at.y < play.y + play.h) {
            if (played) {
                played();
            }

            return;
        }
    }

    if (primary == Primary::Play) {
        if (played) {
            played();
        }
    } else if (opened) {
        opened();
    }
}

void LibraryCard::enter() {
    Widget::enter();

    _rise.toward(1.0F, now(), 0.17, Anim::Curve::CubicOut);
    _play.toward(1.0F, now(), 0.2, Anim::Curve::CubicOut);
    wake();
}

void LibraryCard::leave() {
    Widget::leave();

    _rise.toward(0.0F, now(), 0.17, Anim::Curve::CubicOut);
    _play.toward(0.0F, now(), 0.2, Anim::Curve::CubicOut);
    _badge.toward(0.0F, now(), 0.2, Anim::Curve::CubicOut);
    _badgeRow.leave(now());
    _aimX = 0.0;
    _aimY = 0.0;
    _overPlay = false;
    _overMore = false;

    wake();
}

void LibraryCard::hover(const Pointer &at) {
    _glowX = at.x;
    _glowY = at.y;

    const BLRect card = face();
    _aimX = std::clamp((at.x - card.x - (card.w / 2.0)) / (card.w / 2.0), -1.0, 1.0);
    _aimY = std::clamp((at.y - card.y - (card.h / 2.0)) / (card.h / 2.0), -1.0, 1.0);
    wake();

    const BLRect play = playBox();
    const BLRect more = moreBox();

    const bool onPlay =
            playable && at.x >= play.x && at.x < play.x + play.w && at.y >= play.y && at.y < play.y + play.h;
    const bool onMore =
            !actions.empty() && at.x >= more.x && at.x < more.x + more.w && at.y >= more.y && at.y < more.y + more.h;

    if (onPlay != _overPlay) {
        _overPlay = onPlay;

        _badge.toward(onPlay ? 1.0F : 0.0F, now(), 0.2, Anim::Curve::CubicOut);
        wake();
    }

    if (onMore != _overMore) {
        _overMore = onMore;

        invalidate(onScreen(more));
    }

    if (_badgeRow.hover(at.x, at.y, now())) {
        wake();
    }

    // The pointer light moves with it.
    invalidate();
}

bool LibraryCard::advance(const double now) {
    // Where it was before the tweens moved: the shelf damages this too, but the
    // live list is not ordered, so the card may run first and leave a trail.
    const BLRect was = drawn();
    const Pose laid = pose();

    const float rise = _rise.value();
    const float push = _press.value();
    const float shown = _play.value();
    const float over = _badge.value();
    const float open = _badgeRow.open();
    const double tiltX = _tiltX;
    const double tiltY = _tiltY;
    const float slideX = _slideX.value();
    const float slideY = _slideY.value();

    // What the play badge and the fan covered before they moved.
    const BLRect popWas = popBox();
    const BLRect fanWas = _badgeRow.fanBox(open);

    _rise.advance(now);
    _press.advance(now);
    _play.advance(now);
    _badge.advance(now);
    _badgeRow.advance(now);
    // Closes a fixed share of the gap per unit time, whatever the frame rate. A
    // card left behind comes flat faster, since every frame turned is paid for.
    const double follow = hovered() ? FOLLOW : FOLLOW * 0.5;
    const double step = 1.0 - std::exp(-std::clamp(now - _tilted, 0.0, 0.05) / follow);

    _tilted = now;
    _tiltX += (_aimX - _tiltX) * step;
    _tiltY += (_aimY - _tiltY) * step;

    // Close enough is there: a tail under a hundredth would keep the card in the
    // turned path, which is the dear one, long after it has come to rest.
    if (std::abs(_aimX - _tiltX) < 0.01 && std::abs(_aimY - _tiltY) < 0.01) {
        _tiltX = _aimX;
        _tiltY = _aimY;

        // Flat again, and nothing reads the sheet until it turns once more: a
        // shelf scrolled past a still pointer hands every card a turn, and a
        // third of a megabyte each adds up to more than the library does.
        if (_tiltX == 0.0 && _tiltY == 0.0) {
            _sheet.reset();
            _base.reset();
        }
    }

    const bool tilting = _tiltX != _aimX || _tiltY != _aimY;

    _slideX.advance(now);
    _slideY.advance(now);

    const bool moving = _rise.live() || _press.live() || _play.live() || _badge.live() || _badgeRow.live() || tilting
                        || _slideX.live() || _slideY.live();

    // A tween compared by value, not by being live: its last step ends the run.
    const bool whole = _rise.value() != rise || _press.value() != push || _tiltX != tiltX || _tiltY != tiltY
                       || _slideX.value() != slideX || _slideY.value() != slideY || pose() != laid;

    if (whole) {
        invalidate(was);
        invalidate();
    } else {
        if (_play.value() != shown || _badge.value() != over) {
            invalidate(onScreen(popWas));
            invalidate(onScreen(popBox()));
        }

        if (_badgeRow.open() != open) {
            invalidate(onScreen(fanWas));
            invalidate(onScreen(_badgeRow.fanBox(_badgeRow.open())));
        }
    }

    // The run pill's dot beats on its own clock, so only the pill is repainted.
    const bool beating = StatusIndicator::beats(statusOf(status));

    if (beating && now - _blinked >= BEAT) {
        _blinked = now;
        _dim = !_dim;

        invalidate(onScreen(_statePill));
    }

    if (moving) {
        return true;
    }

    return beating && sleep_until(_blinked + BEAT);
}

void LibraryCard::showMenu() {
    if (root() == nullptr || actions.empty()) {
        return;
    }

    const double tall = Menu::height_of(actions);
    const BLRect more = moreBox();

    auto made = std::make_unique<Menu>(actions, [this](const int action) {
        root()->dismiss();

        if (triggered) {
            triggered(action);
        }
    });

    _menu = root()->layer(Root::POPUPS)->add(std::move(made));

    _menu->place(BLRect{more.x + more.w - Menu::WIDTH, more.y - tall - 4.0, Menu::WIDTH, tall}, root()->type());

    root()->set_dismiss(
            [this] {
                if (_menu != nullptr) {
                    const BLRect was = _menu->box();

                    root()->layer(Root::POPUPS)->erase(_menu);

                    _menu = nullptr;

                    root()->damage(was);
                }
            },
            this);

    _menu->invalidate();
}

}

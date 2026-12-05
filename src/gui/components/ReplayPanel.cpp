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
#include <utility>
#include <vector>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Theme.h"
#include "ttk/system/Text.h"
#include "ttk/toolkit/Root.h"
#include "ttk/toolkit/controls/Pill.h"
#include "ttk/toolkit/layout/Pair.h"
#include "ttk/toolkit/layout/Rule.h"
#include "ttk/toolkit/layout/Spacer.h"
#include "ttk/util/Desktop.h"
#include "ttk/util/Format.h"

#include "core/config/Profile.h"
#include "gui/components/Parts.h"
#include "gui/components/ReplayPanel.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {

using LeftOut = Arguments::ReplayLeftOut;
using Taken = Arguments::TakenDemo;

std::string_view takenSaid(const Taken taken) {
    switch (taken) {
        case Taken::writesOver:
            return "This port writes over it.";
        case Taken::numbers:
            return "This port records into a numbered name beside it.";
        case Taken::stops:
            return "At a vanilla complevel this port refuses to record over it and stops. Pick another name.";
        case Taken::continuesOrWritesOver:
            return "This port goes on from the last save stored in it, or writes over it when it holds none.";
        case Taken::continuesOrStops:
            return "This port goes on from the last save stored in it, or stops when it holds none.";
    }

    return {};
}

std::vector<MultistateSwitch::Choice> modes(const bool continues) {
    std::vector<MultistateSwitch::Choice> out = {
            {.value = static_cast<int>(ReplayMode::Off), .label = "Off"},
            {.value = static_cast<int>(ReplayMode::Record), .label = "Record"},
            {.value = static_cast<int>(ReplayMode::Play), .label = "Play"},
    };

    if (continues) {
        out.push_back({.value = static_cast<int>(ReplayMode::Continue), .label = "Continue"});
    }

    return out;
}

}

namespace components {

using Dialect::Feature;

ReplayPanel::ReplayPanel(Reach *reach, std::function<void()> showGameplay)
    : SummaryPanel("Replay", [reach](const bool open) { reach->config.panels().setReplayOpen(open); }),
      _reach(reach),
      _showGameplay(std::move(showGameplay)) {
    _mode = tools()->append(std::make_unique<MultistateSwitch>([this](const int value) {
        const auto mode = static_cast<ReplayMode>(value);

        follow_open();
        _reach->config.panels().setReplayMode(mode);
        _reach->config.panels().setReplayOpen(mode != ReplayMode::Off);
    }));

    _mode->set_options(modes(false));

    // Last, so it sits against the far edge of the heading.
    _reset = tools()->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Refresh, [this] {
        _reach->ask("Reset the replay settings?",
                    "The profile goes back to recording nothing and playing nothing back. The "
                    "demos already in its replays folder are left where they are.",
                    "Reset",
                    true,
                    [this] { _reach->config.panels().clearReplay(); });
    }));

    _reset->size(Theme::control)->outlined();
    _reset->fixedWidth = Theme::control;

    Box *body = CollapsiblePanel::body();

    body->append(std::make_unique<Rule>());

    _note = body->append(std::make_unique<Label>());
    _note->font(400, Theme::fontSmall)->tone(&Theme::Palette::faint)->wrap();

    // Continuing: the demo played first. The new one is named under Recording.
    _from = body->append(Box::row());
    _from->spacing(8.0)->cross(Box::Place::End);

    _source = _from->append(std::make_unique<Select>(
            "Continue from", [this](const int index) { _reach->config.panels().setReplaySourceIndex(index); }));

    _source->clearable()->tooltip("Played first. Recording goes on from where the player takes over");
    _source->fixedWidth = 340.0;

    GlyphButton *refresh = _from->append(std::make_unique<GlyphButton>(
            Glyphs::Glyph::Refresh, [this] { _reach->config.panels().refreshReplays(); }));

    refresh->size(Theme::control)->outlined()->tooltip("Refresh folder");
    refresh->fixedWidth = Theme::control;

    GlyphButton *browse = _from->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Folder, [this] {
        _reach->files.open("Select a replay",
                           Filters::replay(false),
                           false,
                           false,
                           false,
                           LastDir::REPLAY,
                           Picked::first([this](const std::string &path) {
                               _reach->config.panels().setReplaySource(path);
                               _reach->touch();
                           }));
    }));

    browse->size(Theme::control)->outlined()->tooltip("Continue a demo from somewhere else");
    browse->fixedWidth = Theme::control;

    _from->append(std::make_unique<Spacer>());

    // Recording.
    _record = body->append(Box::column());
    _record->spacing(10.0);

    _name = _record->append(std::make_unique<Field>(
            "Record it as", [this](const std::string &value) { _reach->config.panels().setReplayFile(value); }));

    _name->placeholder("A name for the demo")->mono();

    // Playing back.
    _play = body->append(Box::column());
    _play->spacing(10.0);

    Box *play = _play->append(std::make_unique<Pair>(900.0));

    play->spacing(20.0)->cross(Box::Place::End);

    Box *pick = play->append(Box::row());

    pick->spacing(8.0)->cross(Box::Place::End);

    _file = pick->append(std::make_unique<Select>(
            "Replay", [this](const int index) { _reach->config.panels().setReplayIndex(index); }));

    _file->clearable()->tooltip("The demos in this profile's replays folder, newest first");
    _file->fixedWidth = 340.0;

    _refresh = pick->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Refresh,
                                                          [this] { _reach->config.panels().refreshReplays(); }));

    _refresh->size(Theme::control)->outlined()->tooltip("Refresh folder");
    _refresh->fixedWidth = Theme::control;

    _browse = pick->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Folder, [this] {
        _reach->files.open("Select a replay",
                           Filters::replay(State::get().cfg.features.has(Feature::clientDemo)),
                           false,
                           false,
                           false,
                           LastDir::REPLAY,
                           Picked::first([this](const std::string &path) {
                               _reach->config.panels().setReplayFile(path);
                               _reach->touch();
                           }));
    }));

    _browse->size(Theme::control)->outlined()->tooltip("Play a demo from somewhere else");
    _browse->fixedWidth = Theme::control;

    pick->append(std::make_unique<Spacer>());

    Box *speed = play->append(Box::column());

    // Start, or the trough is drawn over the whole width rather than its tabs.
    speed->spacing(6.0)->cross(Box::Place::Start);

    speed->append(std::make_unique<Label>("How it plays"))->section();

    _speed = speed->append(std::make_unique<MultistateSwitch>(
            [this](const int value) { _reach->config.panels().setReplayPlayback(static_cast<Playback>(value)); }));

    _path = body->append(std::make_unique<Label>());
    _path->font(400, Theme::fontTiny)->tone(&Theme::Palette::faint)->path();
    _path->on_click([] { Desktop::open(State::get().cfg.replayFolder); });
    _path->hint = "Show in file explorer";

    // Compatibility, while recording.
    _tune = body->append(Box::column());
    _tune->spacing(12.0);

    _tune->append(std::make_unique<Rule>());
    _tune->append(std::make_unique<Label>("Compatibility"))->section();

    Box *tune = _tune->append(Box::row());

    tune->spacing(20.0)->cross(Box::Place::Centre);

    _complevel = tune->append(std::make_unique<Label>());
    _complevel->hint = "Set under Gameplay, where it applies to every launch";
    _complevel->on_click([this] {
        if (_showGameplay) {
            _showGameplay();
        }
    });

    _longtics = tune->append(std::make_unique<Toggle>(
            "Long tics", [this](const bool on) { _reach->config.panels().setReplayLongtics(on); }));

    _longtics->hint = "Records turns at the port's own precision rather than vanilla's. A demo "
                      "made this way needs a port that reads them";

    _soloNet = tune->append(std::make_unique<Toggle>(
            "Solo net", [this](const bool on) { _reach->config.panels().setReplaySoloNet(on); }));

    _soloNet->hint = "Plays alone under netgame rules, which is what a recorded run is judged under. Most ports "
                     "need it on again to play back a demo recorded this way";

    tune->append(std::make_unique<Spacer>());
}

std::string ReplayPanel::summary() {
    const State::Cfg &cfg = State::get().cfg;

    const bool records = cfg.replayMode != ReplayMode::Play;

    switch (cfg.replayLeftOut) {
        case LeftOut::off:
            return "Off · nothing is recorded and nothing is played back";
        case LeftOut::server:
            return "a server takes no replay";
        case LeftOut::cannotContinue:
            return "this port cannot continue";
        case LeftOut::noSource:
            return "nothing to continue yet";
        case LeftOut::noName:
            return records ? "no name yet" : "nothing picked yet";
        case LeftOut::none:
            break;
    }

    return (records ? "into " : "") + Format::fit_path(cfg.replayPath, 30);
}

void ReplayPanel::sync() {
    const State::Cfg &cfg = State::get().cfg;
    const Dialect::Features &features = cfg.features;

    set_visible(features.has(Feature::replays));

    if (!features.has(Feature::replays)) {
        return;
    }

    const bool continuing = cfg.replayMode == ReplayMode::Continue;
    const LeftOut leftOut = cfg.replayLeftOut;
    const bool wrong = (leftOut != LeftOut::none && leftOut != LeftOut::off) || !cfg.replayTrouble.empty()
                       || cfg.complevelNeeded || cfg.skillNeeded;

    set_open(cfg.replayOpen);
    summarise(summary(), wrong);

    pill()->set_visible(cfg.replayMode != ReplayMode::Off);
    pill()->set_text(cfg.replayMode == ReplayMode::Play ? "Playing" : "Recording");
    pill()->kind(wrong ? Pill::Kind::Warning : Pill::Kind::None);

    // A profile left on Continue keeps the choice, so it can be moved off it.
    if (const bool offered = features.has(Feature::continues) || continuing; offered != _continueOffered) {
        _continueOffered = offered;
        _mode->set_options(modes(offered));
    }

    _mode->set_current(static_cast<int>(cfg.replayMode));
    _reset->set_enabled(cfg.replaySet);
    _reset->tooltip(cfg.replaySet ? "Put every replay setting back to its default" : "Nothing here has been set");

    _from->set_visible(continuing);
    _record->set_visible(cfg.replayMode == ReplayMode::Record || continuing);
    _play->set_visible(cfg.replayMode == ReplayMode::Play);

    if (cfg.replayMode == ReplayMode::Off) {
        _note->set_visible(true);
        _note->set_text("This profile neither records nor plays anything back. Record "
                        "writes what is played into the profile's own replays folder; Play "
                        "runs one of them back.");
        _note->tone(&Theme::Palette::faint);
    } else if (leftOut == LeftOut::server) {
        _note->set_visible(true);
        _note->set_text("This port starts a server when it hosts. A server records and plays back nothing, so the "
                        "replay is left out of the launch.");
        _note->tone(&Theme::Palette::warning);
    } else if (leftOut == LeftOut::cannotContinue) {
        _note->set_visible(true);
        _note->set_text("This port cannot continue a demo, so the profile launches without one.");
        _note->tone(&Theme::Palette::warning);
    } else if (!cfg.replayTrouble.empty()) {
        _note->set_visible(true);
        _note->set_text(cfg.replayTrouble);
        _note->tone(&Theme::Palette::danger);
    } else if (leftOut == LeftOut::noSource) {
        _note->set_visible(true);
        _note->set_text(cfg.replayFiles.empty() ? "This profile has recorded nothing yet, so there is nothing to "
                                                  "continue. Pick a demo from somewhere else, or record one first."
                                                : "Without a demo picked there is nothing to continue, and the "
                                                  "profile launches an ordinary game.");
        _note->tone(&Theme::Palette::warning);
    } else if (leftOut == LeftOut::noName) {
        _note->set_visible(true);
        _note->set_text(cfg.replayMode == ReplayMode::Record
                                ? "Without a name there is nothing to record into, and the profile launches "
                                  "without recording."
                        : cfg.replayFiles.empty()
                                ? "This profile has recorded nothing yet, so there is nothing to play back. "
                                  "Record writes a demo the next time it is launched."
                                : "Without a demo picked there is nothing to play back, and the profile "
                                  "launches an ordinary game.");
        _note->tone(&Theme::Palette::warning);
    } else if (cfg.complevelNeeded) {
        _note->set_visible(true);
        _note->set_text(cfg.complevelName.empty()
                                ? "This port records only with a complevel, and none is picked. Pick one under "
                                  "Gameplay, or the port stops when the profile launches."
                                : "This port does not record at " + cfg.complevelName
                                          + ". Pick another complevel under Gameplay, or the port stops when the "
                                            "profile launches.");
        _note->tone(&Theme::Palette::warning);
    } else if (cfg.skillNeeded) {
        _note->set_visible(true);
        _note->set_text("This port records only with a skill, and none is picked. Pick one under The run, or "
                        "the port stops when the profile launches.");
        _note->tone(&Theme::Palette::warning);
    } else if (cfg.replayMode != ReplayMode::Play && cfg.replayNameTaken) {
        _note->set_visible(true);
        _note->set_text("A demo by that name is in the folder already. " + std::string(takenSaid(cfg.replayTaken)));
        _note->tone(cfg.replayTaken == Taken::numbers ? &Theme::Palette::faint : &Theme::Palette::warning);
    } else if (!cfg.replayClientDemoInstead.empty()) {
        const bool playing = cfg.replayMode == ReplayMode::Play;

        _note->set_visible(true);
        _note->set_text(playing ? "The port plays " + cfg.replayClientDemoInstead
                                          + " in its place, the client demo by the same name."
                                : "The client demo " + cfg.replayClientDemoInstead
                                          + " is in the folder. The port plays it back in place of this recording.");
        _note->tone(playing ? &Theme::Palette::faint : &Theme::Palette::warning);
    } else if (continuing) {
        _note->set_visible(true);
        _note->set_text("The port plays the demo, and recording goes on from where the player takes over with "
                        "the join key of the port, or from its end.");
        _note->tone(&Theme::Palette::faint);
    } else {
        _note->set_visible(false);
    }

    _source->set_options(cfg.replayFiles);
    _source->set_current(cfg.replaySourceIndex);
    _source->set_enabled(!cfg.replayFiles.empty() || !cfg.replaySource.empty());
    // A demo from elsewhere is not in the list, so its path stands in for the pick.
    _source->placeholder(!cfg.replaySource.empty() ? Format::fit_path(cfg.replaySourcePath, 40)
                         : cfg.replayFiles.empty() ? "Nothing recorded yet"
                                                   : "Nothing picked");

    if (_name->text() != cfg.replayFile && cfg.replayMode != ReplayMode::Play) {
        _name->set_text(cfg.replayFile);
    }

    if (_nameExtension != cfg.replayExtension) {
        _nameExtension = cfg.replayExtension;
        _name->note(std::string(_nameExtension)
                    + " goes on the end by itself, and the file lands in the profile's replays folder");
    }

    _file->set_options(cfg.replayFiles);
    _file->set_current(cfg.replayIndex);
    _file->set_enabled(!cfg.replayFiles.empty());
    _file->placeholder(cfg.replayFiles.empty() ? "Nothing recorded yet" : "Nothing picked");

    std::vector<MultistateSwitch::Choice> speeds = {
            {.value = static_cast<int>(Playback::AsRecorded), .label = "As recorded"},
            {.value = static_cast<int>(Playback::Timed), .label = "Timed"},
    };

    if (features.has(Feature::fastdemo)) {
        speeds.push_back({.value = static_cast<int>(Playback::Fast), .label = "As fast as it draws"});
    }

    _speed->set_options(std::move(speeds));
    _speed->set_current(static_cast<int>(cfg.replayPlayback));
    _speed->parent()->set_visible(features.has(Feature::timedemo) && !cfg.replayPlaysClientDemo);

    _path->set_visible(leftOut == LeftOut::none);
    _path->set_text(cfg.replayPath);

    // A demo played or continued brings its own header. Only solo net must be given again.
    const bool records = cfg.replayMode == ReplayMode::Record;
    const bool tunable = records && (cfg.replayHasComplevel || features.has(Feature::longtics));

    _tune->set_visible(cfg.replayMode != ReplayMode::Off && (tunable || features.has(Feature::soloNet)));

    const std::string title(Dialect::levelTitle(cfg.compatibility));
    std::string level;

    if (!cfg.complevelName.empty()) {
        level = title + ": " + cfg.complevelName;
    } else if (cfg.complevelNeeded) {
        level = "No " + Text::lower(title);
    } else {
        level = title + ": " + std::string(Dialect::PORTS_OWN);
    }

    _complevel->set_visible(records && cfg.replayHasComplevel);
    _complevel->tone(cfg.complevelNeeded ? &Theme::Palette::warning : &Theme::Palette::muted);

    // A label keeps its box when its text changes, and the row sizes this one by its text.
    if (_complevel->text() != level) {
        _complevel->set_text(level);

        if (_complevel->root() != nullptr) {
            _complevel->root()->relayout();
        }
    }

    _longtics->set_visible(records && features.has(Feature::longtics));
    _longtics->set_checked(cfg.replayLongtics);

    _soloNet->set_visible(features.has(Feature::soloNet));
    _soloNet->set_checked(cfg.replaySoloNet);
}

}

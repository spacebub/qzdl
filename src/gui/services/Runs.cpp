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
#include <ctime>
#include <ranges>
#include <utility>

#include "ttk/util/Clock.h"

#include "gui/services/Runs.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {

std::string explain(const int code) {
    return code < 0 ? "It was killed (signal " + std::to_string(-code) + ")."
                    : "It stopped with an error (code " + std::to_string(code) + ").";
}

std::chrono::milliseconds since(const std::chrono::steady_clock::time_point &when) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - when);
}

std::string timeOfDay(const std::chrono::system_clock::time_point &when) {
    const std::time_t at = std::chrono::system_clock::to_time_t(when);
    std::tm broken{};

#ifdef _WIN32
    localtime_s(&broken, &at);
#else
    localtime_r(&at, &broken);
#endif

    std::array<char, 8> written{};
    const size_t length = std::strftime(written.data(), written.size(), "%H:%M", &broken);

    return {written.data(), length};
}

}

Runs::Runs(Clock *clock) : _clock(clock) {
    push();
    pushDock();
}

State::RunState Runs::stateOf(const std::string &key) const {
    const auto found = _runs.find(key);

    return found == _runs.end() ? State::RunState::None : found->second.state;
}

std::string Runs::reasonOf(const std::string &key) const {
    const auto found = _runs.find(key);

    return found == _runs.end() ? std::string() : found->second.reason;
}

const std::string &Runs::titleOf(const std::string &key) const {
    static const std::string none;

    const auto found = _titles.find(key);

    return found == _titles.end() ? none : found->second;
}

State::RunState Runs::lastOf(const std::string &key) const {
    if (const State::RunState state = stateOf(key); state != State::RunState::None) {
        return state;
    }

    const auto found = _times.find(key);

    return found == _times.end() ? State::RunState::None : found->second.end;
}

std::string Runs::sinceOf(const std::string &key) const {
    const auto found = _times.find(key);

    if (found == _times.end()) {
        return {};
    }

    switch (lastOf(key)) {
        case State::RunState::Launching:
            return "Starting since " + timeOfDay(found->second.started);
        case State::RunState::Running:
            return "Running since " + timeOfDay(found->second.started);
        case State::RunState::Stopping:
            return "Stopping";
        case State::RunState::Failed:
            return "Failed at " + timeOfDay(found->second.ended);
        case State::RunState::Closed:
            return "Closed at " + timeOfDay(found->second.ended);
        case State::RunState::None:
            break;
    }

    return {};
}

std::string Runs::text() const {
    const RunLog *open = log(_showing);

    return open == nullptr ? std::string() : open->text();
}

RunLog *Runs::open(const std::string &key) {
    std::unique_ptr<RunLog> &held = _logs[key];

    if (!held) {
        held = std::make_unique<RunLog>(_clock);
        held->published = [this] { pushLines(); };
    }

    std::erase(_order, key);
    _order.push_back(key);
    forget(key);

    return held.get();
}

RunLog *Runs::log(const std::string &key) const {
    const auto found = _logs.find(key);

    return found == _logs.end() ? nullptr : found->second.get();
}

void Runs::forget(const std::string &keep) {
    for (auto each = _order.begin(); _logs.size() > KEPT && each != _order.end();) {
        const std::string &key = *each;

        if (key == keep || key == _showing || std::ranges::find(_docked, key) != _docked.end() || alive(key)) {
            ++each;

            continue;
        }

        _logs.erase(key);
        _times.erase(key);

        // The title outlives the log only as long as a run still wants it: kept for
        // every distinct key, it grows for the life of the process.
        if (!_runs.contains(key)) {
            _titles.erase(key);
        }

        each = _order.erase(each);
    }
}

void Runs::began(const std::string &key,
                 const std::string &title,
                 const std::string &commandLine,
                 const Process::Id id,
                 const Process::Stream output) {
    Run &run = _runs[key];

    // A second launch takes the card. The first becomes an orphan.
    if (run.id != 0 && up(run)) {
        _orphans.push_back(Orphan{.key = key, .id = run.id});
    }

    run.id = id;
    run.title = title;
    run.asked = false;
    _titles[key] = title;
    run.state = State::RunState::Launching;
    run.reason.clear();
    run.since = std::chrono::steady_clock::now();
    _times[key] = Times{.started = std::chrono::system_clock::now(), .ended = {}, .end = State::RunState::None};

    // The new run keeps its tab by the same rule as any other.
    std::erase(_pinned, key);

    RunLog *held = open(key);

    held->clear();
    held->note("Launching " + title + ".");
    held->note("$ " + commandLine);

    dock(key);

    if (output != Process::NOTHING) {
        held->watch(output);
    } else {
        held->note("This profile is not recording the game's output, so only ZDL4's own side of "
                   "it is here.");
    }

    if (_ticker == 0) {
        _ticker = _clock->every(TICK, [this] { sweep(); });
    }

    push();
}

void Runs::refused(const std::string &key, const std::string &title, const std::string &reason) {
    Run &run = _runs[key];

    // The game that was running keeps running, as an orphan.
    if (run.id != 0 && up(run)) {
        _orphans.push_back(Orphan{.key = key, .id = run.id});
    }

    run.id = 0;
    run.title = title;
    run.state = State::RunState::Failed;
    _titles[key] = title;
    run.reason = reason;
    run.since = std::chrono::steady_clock::now();

    open(key)->note("It would not start: " + reason);
    _times[key] = Times{.started = std::chrono::system_clock::now(),
                        .ended = std::chrono::system_clock::now(),
                        .end = State::RunState::Failed};

    if (_ticker == 0) {
        _ticker = _clock->every(TICK, [this] { sweep(); });
    }

    push();
}

bool Runs::up(const Run &run) {
    return run.state == State::RunState::Launching || run.state == State::RunState::Running
           || run.state == State::RunState::Stopping;
}

bool Runs::alive(const std::string &key) const {
    const auto found = _runs.find(key);

    return (found != _runs.end() && up(found->second))
           || std::ranges::any_of(_orphans, [&key](const Orphan &orphan) { return orphan.key == key; });
}

void Runs::dock(const std::string &key) {
    if (std::ranges::find(_docked, key) == _docked.end()) {
        _docked.push_back(key);

        pushDock();
    }
}

void Runs::show(const std::string &key) {
    if (std::ranges::find(_docked, key) == _docked.end()) {
        _pinned.push_back(key);
    }

    dock(key);

    if (_showing != key) {
        _showing = key;

        pushDock();
    }
}

void Runs::hide() {
    if (!_showing.empty()) {
        _showing.clear();

        pushDock();
    }
}

void Runs::toggle(const std::string &key) {
    if (_showing == key) {
        hide();
    } else {
        show(key);
    }
}

void Runs::close(const std::string &key) {
    const auto found = _runs.find(key);
    const bool held = found != _runs.end() && up(found->second) && found->second.id != 0;
    RunLog *const shown = held ? log(key) : nullptr;

    // Orphans go with the card: asked once, then forced.
    bool orphaned = false;

    for (Orphan &orphan : _orphans) {
        if (orphan.key != key) {
            continue;
        }

        if (orphan.asked) {
            Process::force(orphan.id);
        } else {
            Process::stop(orphan.id);
        }

        orphan.asked = true;
        orphaned = true;
    }

    if (held && found->second.state != State::RunState::Stopping) {
        found->second.asked = true;
        set(found->second, State::RunState::Stopping);
        Process::stop(found->second.id);

        if (shown != nullptr) {
            shown->note("ZDL4 asked it to quit.");
        }

        if (_showing == key) {
            _showing.clear();
        }

        pushDock();

        return;
    }

    // A second close forces.
    if (held) {
        Process::force(found->second.id);

        if (shown != nullptr) {
            shown->note("ZDL4 took it down.");
        }

        return;
    }

    if (orphaned) {
        return;
    }

    if (_showing == key) {
        _showing.clear();
    }

    std::erase(_docked, key);
    std::erase(_pinned, key);

    pushDock();
}

void Runs::listen() {
    RunLog *wanted = _showing.empty() ? nullptr : log(_showing);

    if (_watching == wanted) {
        return;
    }

    if (_watching != nullptr) {
        _watching->setActive(false);
    }

    _watching = wanted;
    _shownGeneration = -1;
    _shownCount = 0;
    _shownDropped = 0;

    if (_watching != nullptr) {
        _watching->setActive(true);
    }

    pushLines();
}

void Runs::set(Run &run, const State::RunState state, const std::string &reason) {
    run.state = state;
    run.reason = reason;
    run.since = std::chrono::steady_clock::now();
}

void Runs::sweep() {
    const size_t orphaned = _orphans.size();

    std::erase_if(_orphans, [](const Orphan &orphan) { return Process::poll(orphan.id) != Process::State::Running; });

    // A reaped orphan frees its profile's folder.
    bool moved = _orphans.size() != orphaned;

    // Runs that ended after a stop request lose their tab. The rest keep theirs.
    std::vector<std::string> ended;
    std::vector<std::pair<std::string, State::RunState>> kept;

    for (auto each = _runs.begin(); each != _runs.end();) {
        Run &run = each->second;

        if (up(run)) {
            int code = 0;
            RunLog *held = log(each->first);
            const bool going = run.state == State::RunState::Stopping;

            switch (Process::poll(run.id, &code)) {
                case Process::State::Running:
                    if (run.state == State::RunState::Launching && since(run.since) >= SETTLE) {
                        set(run, State::RunState::Running);
                        moved = true;
                    }

                    break;

                case Process::State::Finished:
                    set(run, State::RunState::Closed);

                    if (held != nullptr) {
                        held->note("It closed.");
                    }

                    moved = true;
                    break;

                case Process::State::Failed: {
                    const bool fault = !run.asked;
                    const std::string said = fault ? explain(code) : "It was stopped.";

                    set(run, fault ? State::RunState::Failed : State::RunState::Closed, fault ? said : std::string());

                    if (held != nullptr) {
                        held->note(said);
                    }

                    moved = true;
                    break;
                }

                case Process::State::Unknown:
                    if (going) {
                        ended.push_back(each->first);
                    }

                    each = _runs.erase(each);
                    moved = true;

                    continue;
            }

            if (going && run.state != State::RunState::Stopping) {
                ended.push_back(each->first);
            } else if (!up(run)) {
                kept.emplace_back(each->first, run.state);
            }

            ++each;

            continue;
        }

        if (since(run.since) >= (run.state == State::RunState::Failed ? FAILED : CLOSED)) {
            each = _runs.erase(each);
            moved = true;

            continue;
        }

        ++each;
    }

    const auto now = std::chrono::system_clock::now();

    for (const auto &[key, state] : kept) {
        _times[key].ended = now;
        _times[key].end = state;
    }

    // A run that ends keeps its tab. Older ended tabs go, unless open or opened by hand.
    if (!kept.empty()) {
        std::erase_if(_docked, [this, &kept](const std::string &each) {
            return !alive(each) && each != _showing && std::ranges::find(_pinned, each) == _pinned.end()
                   && std::ranges::none_of(kept, [&each](const auto &end) { return end.first == each; });
        });

        pushDock();
    }

    for (const std::string &key : ended) {
        _times[key].ended = now;
        _times[key].end = State::RunState::Closed;

        std::erase(_docked, key);
        std::erase(_pinned, key);

        if (_showing == key) {
            _showing.clear();
        }
    }

    if (!ended.empty()) {
        pushDock();
    }

    if (_runs.empty() && _orphans.empty()) {
        _clock->cancel(_ticker);

        _ticker = 0;
    }

    if (moved) {
        push();
    }
}

void Runs::push() {
    State::RunsState &state = State::get().runs;
    std::vector<std::string> logged;

    logged.reserve(_logs.size());

    for (const auto &key : _logs | std::views::keys) {
        logged.push_back(key);
    }

    state.logged = std::move(logged);

    state.busy = !_orphans.empty() || std::ranges::any_of(_runs, [](const auto &entry) { return up(entry.second); });

    state.rev = ++_rev;

    State::get().touch();
}

void Runs::pushDock() {
    State::RunsState &state = State::get().runs;

    state.docked = _docked;
    state.showing = _showing;

    listen();
    push();
}

void Runs::pushLines() {
    State::RunsState &state = State::get().runs;

    if (_watching == nullptr) {
        state.lines.clear();
        state.linesDropped = 0;
        state.lineGeneration++;
        state.live = false;

        State::get().touch();

        return;
    }

    const std::vector<RunLog::Line> &lines = _watching->lines();
    const size_t gone = _watching->dropped() - _shownDropped;

    if (_watching->generation() != _shownGeneration || gone > _shownCount || _shownCount - gone > lines.size()) {
        std::vector<State::LogRow> rows;

        rows.reserve(lines.size());

        for (const RunLog::Line &line : lines) {
            rows.push_back(State::LogRow{.line = line.text, .own = line.own});
        }

        state.lines = std::move(rows);
        state.linesDropped = 0;
        _shownGeneration = _watching->generation();
        state.lineGeneration = _shownGeneration;
    } else {
        // The oldest went off the front there, so they go off the front here.
        state.lines.erase(state.lines.begin(), state.lines.begin() + static_cast<std::ptrdiff_t>(gone));
        state.linesDropped += gone;

        for (size_t row = _shownCount - gone; row < lines.size(); row++) {
            state.lines.push_back(State::LogRow{
                    .line = lines[row].text,
                    .own = lines[row].own,
            });
        }
    }

    _shownDropped = _watching->dropped();
    _shownCount = lines.size();

    state.live = _watching->live();

    State::get().touch();
}

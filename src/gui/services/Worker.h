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

#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

// Runs jobs one after another on a thread that ends when it runs out of them and starts again on the next.
class Worker {
public:
    Worker() = default;

    // Waits for the job under way, so its owner should have asked it to stop.
    ~Worker() {
        {
            const std::scoped_lock hold(_guard);

            _jobs.clear();
        }

        if (_thread.joinable()) {
            _thread.join();
        }
    }

    Worker(const Worker &) = delete;
    Worker &operator=(const Worker &) = delete;
    Worker(Worker &&) = delete;
    Worker &operator=(Worker &&) = delete;

    void run(std::function<void()> job) {
        const std::scoped_lock hold(_guard);

        _jobs.push_back(std::move(job));

        if (_busy) {
            return;
        }

        // A thread that found no more jobs is past the lock and only has to return.
        if (_thread.joinable()) {
            _thread.join();
        }

        _busy = true;
        _thread = std::thread([this] { work(); });
    }

private:
    void work() {
        for (;;) {
            std::function<void()> job;

            {
                const std::scoped_lock hold(_guard);

                if (_jobs.empty()) {
                    _busy = false;

                    return;
                }

                job = std::move(_jobs.front());
                _jobs.pop_front();
            }

            job();
        }
    }

    std::mutex _guard;
    std::deque<std::function<void()>> _jobs;
    bool _busy = false;
    std::thread _thread;
};

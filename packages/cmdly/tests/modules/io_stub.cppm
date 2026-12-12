/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module test_help;

import std.compat;
import skl.cmdly;

export {
    /**
     * A deterministic IO double: it replays queued keys/characters and records
     * everything the terminal writes. Replaces the GoogleMock IOMock the CMake
     * test suite used.
     */
    class RecordingIO : public skl::cmdly::IO {
    public:
        std::deque<skl::cmdly::Key> keys;
        std::deque<char> chars;
        mutable std::vector<std::string> writes;
        size_t cols = 160;
        size_t rows = 24;

        skl::cmdly::Key getKey() override {
            if (keys.empty()) return skl::cmdly::Key::Enter;
            auto key = keys.front();
            keys.pop_front();
            return key;
        }

        char getChar() override {
            if (chars.empty()) return static_cast<char>(-1);
            auto c = chars.front();
            chars.pop_front();
            return c;
        }

        void write(const std::string &data) const override { writes.push_back(data); }

        void getWindowSize(size_t *window_cols, size_t *window_rows) const override {
            *window_cols = cols;
            *window_rows = rows;
        }

        bool wrote(const std::string &text) const {
            for (const auto &entry : writes)
                if (entry == text) return true;
            return false;
        }
    };

    /** A cursor-position reply for a terminal at the top-left corner. */
    inline std::deque<char> cursor_reply() { return {'\033', '[', '1', ';', '1', 'R'}; }
}

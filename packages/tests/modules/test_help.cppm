/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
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
        bool interactive = true;
        bool fail_writes = false;
        std::size_t cols = 160;
        std::size_t rows = 24;
        unsigned sessions = 0;

        [[nodiscard]] bool isInteractive() const override { return interactive; }

        void beginSession() override { ++sessions; }

        void endSession() noexcept override {}

        skl::cmdly::Key getKey() override {
            if (keys.empty()) return skl::cmdly::Key::EndOfFile;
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

        void write(const std::string &data) const override {
            if (fail_writes) throw skl::cmdly::IOError("write failed");
            writes.push_back(data);
        }

        [[nodiscard]] skl::cmdly::Size getWindowSize() const override { return {.cols = cols, .rows = rows}; }

        [[nodiscard]] std::string output() const {
            std::string text;
            for (const auto &entry : writes)
                text += entry;
            return text;
        }

        [[nodiscard]] bool wrote(const std::string &text) const { return output().find(text) != std::string::npos; }

        void type(const std::string &text) {
            for (const char c : text)
                keys.emplace_back(c);
        }
    };

    /** An IO double that feeds a fixed string and then reports end of input. */
    inline std::shared_ptr<RecordingIO> piped_io(const std::string &input) {
        auto io = std::make_shared<RecordingIO>();
        io->interactive = false;
        io->type(input);
        return io;
    }
}

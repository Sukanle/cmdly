/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:formatter;

import std.compat;

export namespace skl::cmdly {

/**
 * Formatter base for the cmdly value types.
 *
 * Every cmdly type that needs formatting renders itself through a str() member
 * returning std::string. Deriving from std::formatter<std::string> keeps the
 * usual format specifications (fill, alignment, width) working:
 *
 *   std::format("{:>8}", skl::cmdly::Key::Enter);
 *
 * Usage:
 *   template<>
 *   struct std::formatter<skl::cmdly::MyType, char> : skl::cmdly::StringLikeFormatter<skl::cmdly::MyType> {};
 */
template<typename T>
struct StringLikeFormatter : std::formatter<std::string, char> {
    template<typename FormatContext>
    auto format(const T &value, FormatContext &ctx) const {
        return std::formatter<std::string, char>::format(value.str(), ctx);
    }
}; /* End of struct StringLikeFormatter */

}   // namespace skl::cmdly

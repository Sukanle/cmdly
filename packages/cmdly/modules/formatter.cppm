/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:formatter;

import std.compat;
import fmt;

export namespace skl::cmdly {

/**
 * Drop-in replacement for fmt::ostream_formatter for the cmdly types.
 *
 * fmt::ostream_formatter only appeared in fmt 9.0 and routes the value
 * through a temporary std::ostream. Every cmdly type that needs formatting
 * already renders itself through a str() member returning std::string, so
 * formatting that member directly gives the same bytes while keeping the
 * requirement at fmt 5.x.
 *
 * Usage:
 *   template<> struct fmt::formatter<skl::cmdly::MyType> : skl::cmdly::StringLikeFormatter<skl::cmdly::MyType> {};
 */
template<typename T>
struct StringLikeFormatter : fmt::formatter<std::string> {
    template<typename FormatContext>
    auto format(const T &value, FormatContext &ctx) const {
        return fmt::formatter<std::string>::format(value.str(), ctx);
    }
}; /* End of struct StringLikeFormatter */

}   // namespace skl::cmdly

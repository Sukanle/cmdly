/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:utf8;

import std.compat;

export namespace skl::cmdly::utf8 {

/// The number of bytes the UTF-8 sequence starting with `first` occupies (0 when invalid).
[[nodiscard]] size_t sequenceLength(unsigned char first);

/// Decodes one code point at `offset`; false when the input is not valid UTF-8.
[[nodiscard]] bool decode(const std::string &text, size_t offset, uint32_t &codepoint, size_t &length);

/// The offset of the code point after the one at `offset`.
[[nodiscard]] size_t next(const std::string &text, size_t offset);

/// The offset of the code point before `offset`.
[[nodiscard]] size_t previous(const std::string &text, size_t offset);

/// Moves `offset` back to the start of a code point.
[[nodiscard]] size_t align(const std::string &text, size_t offset);

/// The number of terminal cells a code point occupies.
[[nodiscard]] size_t width(uint32_t cp);

/// A grapheme cluster: its byte length and the display cells it occupies.
struct Cluster {
    size_t bytes;
    size_t cells;
}; /* End of struct Cluster */

/// The cluster starting at `offset`.
[[nodiscard]] Cluster cluster(const std::string &text, size_t offset);

/// Moves `offset` back to the start of a grapheme cluster.
[[nodiscard]] size_t alignCluster(const std::string &text, size_t offset);

/// The offset of the cluster after the one at `offset`.
[[nodiscard]] size_t nextCluster(const std::string &text, size_t offset);

/// The offset of the cluster before `offset`.
[[nodiscard]] size_t previousCluster(const std::string &text, size_t offset);

/// The display width of the first `bytes` bytes of `text`.
[[nodiscard]] size_t displayWidth(const std::string &text, size_t bytes);

}   // namespace skl::cmdly::utf8

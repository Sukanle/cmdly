/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:utf8;

import std.compat;

export namespace skl::cmdly::utf8 {

inline std::size_t sequenceLength(unsigned char first) {
    if (first < 0X80) return 1;
    if (first >= 0XC2 && first <= 0XDF) return 2;
    if (first >= 0XE0 && first <= 0XEF) return 3;
    if (first >= 0XF0 && first <= 0XF4) return 4;
    return 0;
}

inline bool decode(const std::string &text, std::size_t offset, std::uint32_t &codepoint, std::size_t &length) {
    if (offset >= text.size()) return false;
    const auto first = static_cast<unsigned char>(text[offset]);
    length = sequenceLength(first);
    if (length == 0 || offset + length > text.size()) return false;
    codepoint = first & (length == 1 ? 0X7F : (0X7F >> length));
    for (std::size_t i = 1; i < length; ++i) {
        const auto byte = static_cast<unsigned char>(text[offset + i]);
        if ((byte & 0XC0) != 0X80) return false;
        codepoint = (codepoint << 6) | (byte & 0x3f);
    }
    if ((length == 2 && codepoint < 0X80)
        || (length == 3 && codepoint < 0X800)
        || (length == 4 && codepoint < 0X10000)
        || (codepoint >= 0XD800 && codepoint <= 0XDFFF)
        || codepoint > 0X10FFFF)
        return false;
    return true;
}

inline std::size_t next(const std::string &text, std::size_t offset) {
    if (offset >= text.size()) return text.size();
    std::uint32_t cp = 0;
    std::size_t length = 0;
    if (!decode(text, offset, cp, length)) length = 1;
    return std::min(text.size(), offset + length);
}

inline std::size_t previous(const std::string &text, std::size_t offset) {
    offset = std::min(offset, text.size());
    if (offset == 0) return 0;
    std::size_t start = offset - 1;
    for (std::size_t i = 0; i < 3 && start > 0 && (static_cast<unsigned char>(text[start]) & 0XC0) == 0X80; ++i)
        --start;
    std::uint32_t cp = 0;
    std::size_t length = 0;
    return decode(text, start, cp, length) && start + length == offset ? start : offset - 1;
}

inline std::size_t align(const std::string &text, std::size_t offset) {
    offset = std::min(offset, text.size());
    if (offset == text.size()) return offset;
    while (offset > 0 && (static_cast<unsigned char>(text[offset]) & 0XC0) == 0X80)
        --offset;
    return offset;
}

inline std::size_t width(std::uint32_t cp) {
    if (cp == 0) return 0;
    if (cp < 0X20 || (cp >= 0X7F && cp < 0XA0)) return 0;
    if ((cp >= 0X0300 && cp <= 0X036F)
        || (cp >= 0X1AB0 && cp <= 0X1AFF)
        || (cp >= 0X1DC0 && cp <= 0X1DFF)
        || (cp >= 0X20D0 && cp <= 0X20FF)
        || (cp >= 0XFE20 && cp <= 0XFE2F)
        || cp == 0X200D
        || (cp >= 0XFE00 && cp <= 0XFE0F))
        return 0;
    if (cp >= 0X1100
        && (cp <= 0X115F
            || cp == 0X2329
            || cp == 0X232A
            || (cp >= 0X2E80 && cp <= 0XA4CF)
            || (cp >= 0XAC00 && cp <= 0XD7A3)
            || (cp >= 0XF900 && cp <= 0XFAFF)
            || (cp >= 0XFE10 && cp <= 0XFE19)
            || (cp >= 0XFE30 && cp <= 0XFE6F)
            || (cp >= 0XFF00 && cp <= 0XFF60)
            || (cp >= 0XFFE0 && cp <= 0XFFE6)
            || (cp >= 0X1F300 && cp <= 0X1FAFF)
            || (cp >= 0X20000 && cp <= 0X3FFFD)))
        return 2;
    return 1;
}

struct Cluster {
    std::size_t bytes;
    std::size_t cells;
}; /* End of structr Cluster */

inline Cluster cluster(const std::string &text, const std::size_t offset) {
    std::uint32_t cp = 0;
    std::size_t size = 0;
    if (!decode(text, offset, cp, size)) return {.bytes = 1, .cells = 1};

    std::size_t pos = offset + size;
    std::size_t cells = width(cp);
    bool joined = false;
    const bool regional = (cp >= 0X1F1E6 && cp <= 0X1F1FF);
    while (pos < text.size()) {
        std::uint32_t next_cp = 0;
        std::size_t next_size = 0;
        if (!decode(text, pos, next_cp, next_size)) break;
        const bool combining = (next_cp >= 0X0300 && next_cp <= 0X036F)
                            || (next_cp >= 0X1AB0 && next_cp <= 0X1AFF)
                            || (next_cp >= 0X1DC0 && next_cp <= 0X1DFF)
                            || (next_cp >= 0X20D0 && next_cp <= 0X20FF)
                            || (next_cp >= 0XFE00 && next_cp <= 0XFE0F)
                            || (next_cp >= 0XFE20 && next_cp <= 0XFE2F);
        const bool modifier = next_cp >= 0X1F3FB && next_cp <= 0X1F3FF;
        if (combining || modifier) {
            if (next_cp == 0XFE0F) cells = std::max<std::size_t>(cells, 2);
            pos += next_size;
        } else if (next_cp == 0X200D) {
            std::uint32_t joined_cp = 0;
            std::size_t joined_size = 0;
            if (!decode(text, pos + next_size, joined_cp, joined_size)) break;
            joined = true;
            cells = std::max(cells, width(joined_cp));
            pos += next_size + joined_size;
        } else if (regional && next_cp >= 0X1F1E6 && next_cp <= 0X1F1FF && pos == offset + size) {
            cells = 2;
            pos += next_size;
        } else
            break;
    }
    if (joined) cells = std::max<std::size_t>(cells, 2);
    return {.bytes = pos - offset, .cells = cells};
}

inline std::size_t alignCluster(const std::string &text, std::size_t offset) {
    offset = std::min(offset, text.size());
    std::size_t pos = 0;
    while (pos < offset) {
        const auto end = pos + cluster(text, pos).bytes;
        if (end > offset) return pos;
        pos = end;
    }
    return offset;
}

inline std::size_t nextCluster(const std::string &text, std::size_t offset) {
    offset = alignCluster(text, offset);
    return offset < text.size() ? offset + cluster(text, offset).bytes : offset;
}

inline std::size_t previousCluster(const std::string &text, std::size_t offset) {
    offset = alignCluster(text, offset);
    if (offset == 0) return 0;
    std::size_t pos = 0;
    std::size_t previous_pos = 0;
    while (pos < offset) {
        previous_pos = pos;
        pos += cluster(text, pos).bytes;
    }
    return previous_pos;
}

inline std::size_t displayWidth(const std::string &text, const std::size_t bytes) {
    std::size_t result = 0;
    for (std::size_t i = 0; i < std::min(bytes, text.size());) {
        const auto part = cluster(text, i);
        if (i + part.bytes > bytes) break;
        result += part.cells;
        i += part.bytes;
    }
    return result;
}

}   // namespace skl::cmdly::utf8

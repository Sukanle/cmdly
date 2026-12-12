/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:key_decoder;

import std.compat;
import :key;
import :utf8;

export namespace skl::cmdly {

class KeyDecoder {
public:
    static constexpr size_t DefaultMaxPasteBytes = 1'024 * 1'024;

    explicit KeyDecoder(const size_t max_paste_bytes = DefaultMaxPasteBytes);
    void feed(const uint8_t byte);

    [[nodiscard]] bool hasKey() const;
    [[nodiscard]] bool pasting() const;
    [[nodiscard]] bool pending() const;

    [[nodiscard]] std::optional<Key> nextKey();

    void flush();
    void reset();

private:
    std::string _sequence;
    std::string _utf8_sequence;
    size_t _utf8_expected = 0;
    std::deque<Key> _keys;
    bool _pasting = false;
    const size_t _max_paste_bytes;
    bool _paste_overflow = false;
    std::string _paste_data;
    std::string _paste_end_match;

    void feedPaste(const uint8_t byte);
    void complete();
}; /* End of class KeyDecoder */

}   // namespace skl::cmdly

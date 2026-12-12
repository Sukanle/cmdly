/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

namespace skl::cmdly {

KeyDecoder::KeyDecoder(const size_t max_paste_bytes)
    : _max_paste_bytes(max_paste_bytes) {}

void KeyDecoder::feed(const uint8_t byte) {
    if (_pasting) {
        feedPaste(byte);
        return;
    }
    if (!_utf8_sequence.empty()) {
        if ((byte & 0XC0) == 0X80) {
            _utf8_sequence.push_back(static_cast<char>(byte));
            if (_utf8_sequence.size() == _utf8_expected) {
                uint32_t cp = 0;
                size_t length = 0;
                if (utf8::decode(_utf8_sequence, 0, cp, length)) _keys.push_back(Key::Text(_utf8_sequence));
                _utf8_sequence.clear();
            }
            return;
        }
        _utf8_sequence.clear();
    }
    if (_sequence.empty() && byte >= 0X80) {
        _utf8_expected = utf8::sequenceLength(byte);
        if (_utf8_expected > 1) _utf8_sequence.assign(1, static_cast<char>(byte));
        return;
    }

    if (_sequence.empty()) {
        if (byte == 0X1B)
            _sequence.push_back('\x1b');
        else
            _keys.emplace_back(static_cast<char>(byte));

        return;
    }

    if (_sequence.size() == 1) {
        if (byte == '[' || byte == 'O') {
            _sequence.push_back(static_cast<char>(byte));
            return;
        }
        if (byte == 0X1B) {
            _keys.push_back(Key::Esc);
            // The second ESC starts a new, still pending sequence.
            // Keep it so a timeout yields another ESC and a following
            // character can form an Alt key or a control sequence.
            _sequence.assign(1, '\x1b');
            return;
        }
        _sequence.push_back(static_cast<char>(byte));
        complete();
        return;
    }

    if (_sequence[1] == '[') {
        if (byte < 0X20 || byte > 0X7E || _sequence.size() >= 34) {
            complete();
            feed(byte);
            return;
        }
        _sequence.push_back(static_cast<char>(byte));
        if (byte >= 0X40) complete();

    } else {
        _sequence.push_back(static_cast<char>(byte));
        complete();
    }
}

[[nodiscard]] bool KeyDecoder::hasKey() const { return !_keys.empty(); }

[[nodiscard]] bool KeyDecoder::pasting() const { return _pasting; }

[[nodiscard]] bool KeyDecoder::pending() const { return !_sequence.empty() || !_utf8_sequence.empty(); }

std::optional<Key> KeyDecoder::nextKey() {
    if (_keys.empty()) return std::nullopt;
    Key key = _keys.front();
    _keys.pop_front();
    return key;
}

void KeyDecoder::flush() {
    _utf8_sequence.clear();
    if (_pasting) {
        // Incomplete paste is discarded; it must never turn into an Enter event.
        _paste_data.clear();
        _paste_end_match.clear();
        _pasting = false;
        _paste_overflow = false;
        _keys.push_back(Key::Paste(""));
    }
    if (_sequence.empty()) return;
    if (_sequence.size() == 1) {
        _keys.push_back(Key::Esc);
        _sequence.clear();
        return;
    }
    complete();
}

void KeyDecoder::reset() {
    _sequence.clear();
    _utf8_sequence.clear();
    _keys.clear();
    _pasting = false;
    _paste_overflow = false;
    _paste_data.clear();
    _paste_end_match.clear();
}

void KeyDecoder::feedPaste(const uint8_t byte) {
    static const std::string end = "\x1b[201~";
    _paste_end_match.push_back(static_cast<char>(byte));
    while (!_paste_end_match.empty() && end.compare(0, _paste_end_match.size(), _paste_end_match) != 0) {
        const auto c = static_cast<unsigned char>(_paste_end_match.front());
        if (!_paste_overflow && (c == '\r' || c == '\n' || c == '\t'))
            _paste_data.push_back(' ');
        else if (!_paste_overflow && c >= 0X20 && c != 0X7F)
            _paste_data.push_back(static_cast<char>(c));

        if (_paste_data.size() > _max_paste_bytes) {
            // discard the entire paste but keep consuming until ESC[201~
            _paste_data.clear();
            _paste_overflow = true;
        }
        _paste_end_match.erase(0, 1);
    }
    if (_paste_end_match == end) {
        _keys.push_back(Key::Paste(_paste_overflow ? "" : _paste_data));
        _pasting = false;
        _paste_overflow = false;
        _paste_data.clear();
        _paste_end_match.clear();
    }
}


namespace {

/// One escape sequence a terminal sends for a named key.
struct KeyBinding {
    std::string_view sequence;
    Key key;
};

}   // namespace

void KeyDecoder::complete() {
    if (_sequence == "\x1b[200~") {
        _pasting = true;
        _paste_overflow = false;
        _paste_data.clear();
        _paste_end_match.clear();
        _sequence.clear();
        return;
    }

    // A table instead of a chain of comparisons: each named key is one row.
    // Most canonical sequences (for example "\x1b[A") need no entry, because
    // the fallback below builds the same Key. The aliases and the encodings
    // whose canonical form differs do. The table is local so that it is
    // initialised after the Key constants, which live in another unit.
    // clang-format off
    static const KeyBinding bindings[] = {
        {"\x1bOA", Key::ArrowUp},
        {"\x1bOB", Key::ArrowDown},
        {"\x1bOC", Key::ArrowRight},
        {"\x1bOD", Key::ArrowLeft},
        {"\x1bOH", Key::Home},
        {"\x1b[1~", Key::Home},
        {"\x1b[7~", Key::Home},
        {"\x1bOF", Key::End},
        {"\x1b[4~", Key::End},
        {"\x1b[8~", Key::End},
        {"\x1b[2~", Key::Insert},
        {"\x1b[3~", Key::Delete},
        {"\x1b[5~", Key::PageUp},
        {"\x1b[6~", Key::PageDown},
        {"\x1b[11~", Key::F1},
        {"\x1b[12~", Key::F2},
        {"\x1b[13~", Key::F3},
        {"\x1b[14~", Key::F4},
        {"\x1b[15~", Key::F5},
        {"\x1b[17~", Key::F6},
        {"\x1b[18~", Key::F7},
        {"\x1b[19~", Key::F8},
        {"\x1b[20~", Key::F9},
        {"\x1b[21~", Key::F10},
        {"\x1b[23~", Key::F11},
        {"\x1b[24~", Key::F12},
        {"\x1b[29~", Key::Menu},
    };
    // clang-format on

    const auto found =
        std::ranges::find_if(bindings, [this](const KeyBinding &binding) { return binding.sequence == _sequence; });
    if (found != std::end(bindings)) {
        _keys.push_back(found->key);
    } else {
        _keys.emplace_back(_sequence);
    }
    _sequence.clear();
}

}   // namespace skl::cmdly

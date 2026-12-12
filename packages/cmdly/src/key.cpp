/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

namespace skl::cmdly {


Key Key::Ctrl(const char c) { return Key(static_cast<char>(c - 'a' + 1)); }

Key Key::Alt(const char c) { return Key(std::string("\033") + c); }

Key::Key(const char code)
    : _code(code)
    , _special(false) {}

Key::Key(std::string sequence)
    : _code(0)
    , _special(true)
    , _sequence(std::move(sequence)) {
    if (!_sequence.empty() && _sequence[0] == '^') _sequence[0] = '\033';
}

Key Key::Paste(const std::string &text) {
    Key key(0);
    key._text = text;
    key._paste = true;
    return key;
}

bool Key::isPaste() const { return _paste; }

Key Key::Text(const std::string &text) {
    Key key(0);
    key._text = text;
    return key;
}

const std::string &Key::text() const { return _text; }

char Key::code() const { return _code; }

std::string Key::sequence() const { return _sequence; }

bool Key::isSpecial() const { return _special; }

bool Key::isPrintable() const { return !_special && (!_text.empty() || isprint(static_cast<unsigned char>(_code))); }

std::string Key::str() const {
    if (_special) return _sequence;
    return _text.empty() ? std::to_string(_code) : _text;
}

std::string Key::info() const {
    std::string text = "<Key ";
    if (_special) {
        text += "sequence=\"";
        for (const char c : _sequence) {
            if (isprint(static_cast<unsigned char>(c)))
                text += c;
            else if (c == '\033')
                text += '^';
            else
                std::format_to(std::back_inserter(text), "\\{}", static_cast<int>(c));
        }
        text += '"';
    } else {
        text += "code=\"";
        if (isprint(static_cast<unsigned char>(_code)))
            text += _code;
        else
            std::format_to(std::back_inserter(text), "\\{}", static_cast<int>(_code));
        text += '"';
    }
    text += '>';

    return text;
}

bool operator<(const Key &key1, const Key &key2) { return key1.str() < key2.str(); }

bool operator==(const Key &key1, const Key &key2) {
    return (key1._code == key2._code) && (key1._special == key2._special) && (key1._sequence == key2._sequence);
}

bool operator!=(const Key &key1, const Key &key2) { return !(key1 == key2); }

}   // namespace skl::cmdly

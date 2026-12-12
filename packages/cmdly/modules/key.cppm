/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:key;

import std.compat;
import :formatter;
import :utf8;

export namespace skl::cmdly {

class Key {
public:
    static Key Any;
    static Key Tab;
    static Key Enter;
    static Key Esc;
    static Key EndOfFile;
    static Key Backspace;
    static Key ArrowUp;
    static Key ArrowDown;
    static Key ArrowRight;
    static Key ArrowLeft;
    static Key End;
    static Key Home;
    static Key F1;
    static Key F2;
    static Key F3;
    static Key F4;
    static Key F5;
    static Key F6;
    static Key F7;
    static Key F8;
    static Key F9;
    static Key F10;
    static Key F11;
    static Key F12;
    static Key PageUp;
    static Key PageDown;
    static Key Delete;
    static Key Menu;
    static Key Insert;

    static Key Ctrl(const char c);

    static Key Alt(const char c);

    explicit Key(const char code);

    explicit Key(std::string sequence);
    static Key Paste(const std::string &text);

    [[nodiscard]] bool isPaste() const;

    static Key Text(const std::string &text);

    [[nodiscard]] const std::string &text() const;

    [[nodiscard]] char code() const;

    [[nodiscard]] std::string sequence() const;

    [[nodiscard]] bool isSpecial() const;

    [[nodiscard]] bool isPrintable() const;

    [[nodiscard]] std::string str() const;

    [[nodiscard]] std::string info() const;

    friend bool operator<(const Key &key1, const Key &key2);

    friend bool operator==(const Key &key1, const Key &key2);

    friend bool operator!=(const Key &key1, const Key &key2);

private:
    char _code;
    bool _special;
    std::string _sequence;
    std::string _text;
    bool _paste = false;
}; /* End of class Key */

}   // namespace skl::cmdly

export {
    template<>
    struct std::formatter<skl::cmdly::Key, char> : skl::cmdly::StringLikeFormatter<skl::cmdly::Key> {};
}

/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:cursor;

import std.compat;
import :line;
import :io;
import :utf8;

export namespace skl::cmdly {

class Cursor {
public:
    explicit Cursor(Line &line, const std::shared_ptr<IO> &);

    [[nodiscard]] uint32_t row() const;

    [[nodiscard]] uint32_t col() const;

    void moveLeft() const;
    void moveRight() const;

    void moveToHome() const;
    void moveToEnd() const;

    void rebaseToCurrentRow() const;

    [[nodiscard]] size_t previousWordOffset() const;
    [[nodiscard]] size_t nextWordOffset() const;
    void moveWordLeft() const;
    void moveWordRight() const;

    [[nodiscard]] std::string removeText(const size_t start, const size_t end) const;

    void putChar(const char c) const;
    void putText(const std::string &text) const;

    void eatChar() const;
    void deleteChar() const;

private:
    Line &line_;
}; /* End of class Cursor */

}   // namespace skl::cmdly

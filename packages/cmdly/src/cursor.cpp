/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace {
bool isWordAt(const std::string &text, const size_t pos) {
    if (pos >= text.size()) {
        return false;
    }
    const auto c = static_cast<unsigned char>(text[pos]);
    return c >= 0X80 || isalnum(c) || c == '_';
}
}   // namespace

namespace skl::cmdly {

Cursor::Cursor(Line &line, const std::shared_ptr<IO> &)
    : _line(line) {}

uint32_t Cursor::row() const { return static_cast<uint32_t>(_line.cursorRow()); }

uint32_t Cursor::col() const { return static_cast<uint32_t>(_line.cursorCol()); }

void Cursor::moveLeft() const {
    if (_line.cursorOffset() > 0) _line.setCursorOffset(utf8::previousCluster(_line.content(), _line.cursorOffset()));
}

void Cursor::moveRight() const {
    if (_line.cursorOffset() < _line.content().size())
        _line.setCursorOffset(utf8::nextCluster(_line.content(), _line.cursorOffset()));
}

void Cursor::moveToHome() const { _line.setCursorOffset(0); }

void Cursor::rebaseToCurrentRow() const { _line.rebaseToCurrentRow(); }

void Cursor::moveToEnd() const { _line.setCursorOffset(_line.content().size()); }

size_t Cursor::previousWordOffset() const {
    const auto text = _line.content();
    size_t pos = _line.cursorOffset();
    while (pos > 0 && !isWordAt(text, utf8::previousCluster(text, pos)))
        pos = utf8::previousCluster(text, pos);
    while (pos > 0 && isWordAt(text, utf8::previousCluster(text, pos)))
        pos = utf8::previousCluster(text, pos);
    return pos;
}

size_t Cursor::nextWordOffset() const {
    const auto text = _line.content();
    size_t pos = _line.cursorOffset();
    while (pos < text.size() && !isWordAt(text, pos))
        pos = utf8::nextCluster(text, pos);
    while (pos < text.size() && isWordAt(text, pos))
        pos = utf8::nextCluster(text, pos);
    return pos;
}

void Cursor::moveWordLeft() const { _line.setCursorOffset(previousWordOffset()); }
void Cursor::moveWordRight() const { _line.setCursorOffset(nextWordOffset()); }

std::string Cursor::removeText(const size_t start, const size_t end) const {
    const auto content = _line.content();
    if (start >= end || end > content.size()) return "";
    const auto removed = content.substr(start, end - start);
    _line.removeRange(_line.prompt().size() + start, end - start);
    _line.setCursorOffset(start, false);
    _line.update();
    return removed;
}

void Cursor::putChar(const char c) const { putText(std::string(1, c)); }

void Cursor::putText(const std::string &text) const {
    _line.insertText(_line.prompt().size() + _line.cursorOffset(), text);
    _line.setCursorOffset(_line.cursorOffset() + text.size(), false);
    _line.update();
}

void Cursor::eatChar() const {
    if (_line.cursorOffset() > 0) {
        const size_t start = utf8::previousCluster(_line.content(), _line.cursorOffset());
        _line.removeRange(_line.prompt().size() + start, _line.cursorOffset() - start);
        _line.setCursorOffset(start, false);
        _line.update();
    }
}

void Cursor::deleteChar() const {
    if (_line.cursorOffset() < _line.content().size()) {
        const size_t end = utf8::nextCluster(_line.content(), _line.cursorOffset());
        _line.removeRange(_line.prompt().size() + _line.cursorOffset(), end - _line.cursorOffset());
        _line.update();
    }
}

}   // namespace skl::cmdly

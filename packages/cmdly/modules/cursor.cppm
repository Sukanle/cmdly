/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:cursor;

import std.compat;
import :exception;
import :line;
import :io;

export namespace skl::cmdly {

/**
 * Tracks the terminal cursor while a line is edited.
 *
 * A cursor position is best effort. When the terminal cannot answer the DSR
 * query, IO::getCursorPosition() returns false and Cursor uses relative motion
 * instead of an absolute position. A reply that is present but invalid (a 0
 * row or column, which ANSI DSR never produces) is a protocol error and throws
 * CursorError; that distinction keeps "unsupported terminal" separate from
 * "broken terminal".
 */
class Cursor {
public:
    explicit Cursor(Line &line, const std::shared_ptr<IO> &io)
        : _line(line)
        , _io(io) {
        init();
    }

    void init() {
        readPosition();
        _col = static_cast<uint32_t>(_line.prompt().length() + 1);
        updatePosition();
    }

    [[nodiscard]] uint32_t row() const { return _row; }

    [[nodiscard]] uint32_t col() const { return _col; }

    void moveLeft() {
        if (_col > (_line.prompt().length() + 1)) {
            _col--;
            updatePosition();
        }
    }

    void moveRight() {
        if (_col <= _line.length()) {
            _col++;
            updatePosition();
        }
    }

    void moveToHome() {
        _col = _line.prompt().length() + 1;
        updatePosition();
    }

    void moveToEnd() {
        _col = _line.length() + 1;
        updatePosition();
    }

    void putChar(char c) {
        _line.insert(static_cast<int>(_col - 1), c);
        _line.update();
        _col++;
        updatePosition();
    }

    void eatChar() {
        if (_col > (_line.prompt().length() + 1)) {
            _line.remove(static_cast<int>(_col - 2));
            _line.update();
            _col--;
            updatePosition();
        }
    }

private:
    Line &_line;
    std::shared_ptr<IO> _io;
    uint32_t _row = 1;
    uint32_t _col = 1;
    bool _position_known = false;

    void readPosition() {
        _position_known = _io->getCursorPosition(_row, _col);
        if (!_position_known) {
            _row = 1;
            _col = 1;
            return;
        }

        // DSR reports a 1-based position. A parsed reply with a 0 coordinate is
        // not "unknown" (the terminal answered); it is a protocol violation.
        if (_row == 0 || _col == 0) {
            throw CursorError(std::make_error_code(std::errc::protocol_error),
                "terminal reported an invalid cursor position");
        }
    }

    void updatePosition() {
        if (_position_known) {
            *_io << "\033[" << _row << ";" << _col << "H";
            return;
        }

        // Without a DSR reply the absolute row is unknown. Keep the cursor on
        // the current line and move relative to its start instead of jumping to
        // a guessed absolute position.
        *_io << "\r";
        if (_col > 1) *_io << "\033[" << (_col - 1) << "C";
    }
}; /* End of class Cursor */

} /* End of namespace cmdly */

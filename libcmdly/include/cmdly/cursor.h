/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

#ifndef CMDLY_CURSOR_H
#define CMDLY_CURSOR_H

#include <stdint.h>
#include <memory>

#include "cmdly/exception.h"
#include "cmdly/line.h"
#include "cmdly/io.h"

namespace cmdly {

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

#endif /* !CMDLY_CURSOR_H */

/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

#ifndef CMDLY_IO_H
#define CMDLY_IO_H

#include <stdint.h>

#include <poll.h>
#include <unistd.h>

#include <cstdio>

#include <cmdly/exception.h>
#include <cmdly/key.h>

namespace cmdly {

class IO {
public:
    virtual ~IO() = default;
    virtual Key getKey() = 0;
    virtual char getChar() = 0;
    virtual void write(const std::string &data) const = 0;
    virtual void getWindowSize(size_t *cols, size_t *rows) const = 0;

    /**
     * Ask the terminal for the cursor position with a DSR query (ESC[6n).
     *
     * Returns false when the transport cannot answer, for example when stdout is
     * redirected, the reply times out, or the reply is malformed. Callers must
     * treat that as "position unknown" and fall back to relative cursor motion.
     * The default implementation keeps the historical blocking getChar() loop so
     * existing IO implementations and test doubles continue to work.
     */
    virtual bool getCursorPosition(uint32_t &row, uint32_t &col) {
        write("\033[6n");
        char data[32] = {0};
        for (size_t i = 0; i < sizeof(data) - 1; ++i) {
            data[i] = getChar();
            if (data[i] < 0 || data[i] == 'R') break;
        }

        unsigned int parsed_row = 0;
        unsigned int parsed_col = 0;
        if (std::sscanf(data, "\033[%u;%uR", &parsed_row, &parsed_col) != 2) return false;
        row = parsed_row;
        col = parsed_col;
        return true;
    }

    const IO &operator<<(const Key &key) const {
        write(key.str());
        return *this;
    }

    const IO &operator<<(const std::string &s) const {
        write(s);
        return *this;
    }

    const IO &operator<<(uint32_t v) const {
        write(std::to_string(v));
        return *this;
    }
}; /* End of class IO */

class StandardIO : public IO {
public:
    StandardIO() = default;

    Key getKey() override {
        char buf[16] = {0};
        ::fflush(stdout);
        enterRawMode();
        auto len = read(STDIN_FILENO, buf, sizeof(buf));
        exitRawMode();
        if (len <= 0) return Key::Ctrl('d');
        if (len == 1) return Key(buf[0]);
        return Key(std::string(buf, len));
    }

    char getChar() override {
        char c;
        ssize_t len = 0;

        enterRawMode();
        do {
            len = read(STDIN_FILENO, &c, 1);
            if (len < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) continue;
            break;
        } while (true);
        exitRawMode();

        if (len != 1) return -1;

        return c;
    }

    bool getCursorPosition(uint32_t &row, uint32_t &col) override {
        if (_cursor_position_unsupported) return false;
        if (::isatty(STDIN_FILENO) == 0 || ::isatty(STDOUT_FILENO) == 0) return false;

        write("\033[6n");

        char data[32] = {0};
        size_t length = 0;
        enterRawMode();
        while (length < sizeof(data) - 1) {
            struct pollfd pfd = {STDIN_FILENO, POLLIN, 0};
            if (::poll(&pfd, 1, 100) <= 0) break;
            const ssize_t read_len = ::read(STDIN_FILENO, &data[length], 1);
            if (read_len != 1) break;
            if (length == 0 && data[0] != '\033') break;
            if (data[length] == 'R') {
                ++length;
                break;
            }
            ++length;
        }
        exitRawMode();

        unsigned int parsed_row = 0;
        unsigned int parsed_col = 0;
        if (std::sscanf(data, "\033[%u;%uR", &parsed_row, &parsed_col) == 2) {
            row = parsed_row;
            col = parsed_col;
            return true;
        }

        // Do not query again on every prompt when this terminal never answers.
        _cursor_position_unsupported = true;
        return false;
    }

    void getWindowSize(size_t *cols, size_t *rows) const override {
        struct winsize ws = {};
        ioctl(STDIN_FILENO, TIOCGWINSZ, &ws);
        *cols = ws.ws_col;
        *rows = ws.ws_row;
        *cols = *cols > 1 ? *cols : 160;
        *rows = *rows > 1 ? *rows : 24;
    }

    void write(const std::string &data) const override {
        size_t bytes_written = 0;
        while (bytes_written < data.length()) {
            ssize_t retval = ::write(STDOUT_FILENO, data.c_str() + bytes_written, data.length() - bytes_written);
            if (retval < 0) {
                throw IOError("could not write data");
            }
            bytes_written += retval;
        }
    }

protected:
    struct termios _term{};
    bool _cursor_position_unsupported = false;

    void enterRawMode() {
        tcgetattr(STDIN_FILENO, &_term);
        struct termios term = _term;
        term.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
        term.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
        term.c_cflag |= CS8;
        term.c_cc[VMIN] = 1;
        term.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &term);
    }

    void exitRawMode() const { tcsetattr(STDIN_FILENO, TCSADRAIN, &_term); }

}; /* End of class StandardIO */


class DummyIO : public IO {
public:
    Key getKey() override { return Key::Enter; }

    char getChar() override { return 'a'; }

    void write([[maybe_unused]] const std::string &buf) const override {}
}; /* End of class DummyIO */

}   // namespace cmdly

#endif /* !CMDLY_IO_H */

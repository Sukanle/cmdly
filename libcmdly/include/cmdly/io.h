/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

#ifndef CMDLY_IO_H
#define CMDLY_IO_H

#include <stdint.h>

#include <cstdio>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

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
#ifdef _WIN32
    StandardIO() { enableVirtualTerminalProcessing(); }
    ~StandardIO() override { restoreConsoleMode(); }
#else
    StandardIO() = default;
#endif

    Key getKey() override {
        char buf[16] = {0};
        ::fflush(stdout);
        enterRawMode();
        auto len = readInput(buf, sizeof(buf));
        exitRawMode();
        if (len <= 0) return Key::Ctrl('d');
        if (len == 1) return Key(buf[0]);
        return Key(std::string(buf, static_cast<size_t>(len)));
    }

    char getChar() override {
        char c = 0;
        int len = 0;

        enterRawMode();
        do {
            len = readInput(&c, 1);
            if (len >= 0) break;
            if (!isInterrupted()) break;
        } while (true);
        exitRawMode();

        if (len != 1) return -1;

        return c;
    }

    void getWindowSize(size_t *cols, size_t *rows) const override {
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO info = {};
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
            *cols = static_cast<size_t>(info.srWindow.Right - info.srWindow.Left + 1);
            *rows = static_cast<size_t>(info.srWindow.Bottom - info.srWindow.Top + 1);
        } else {
            *cols = 0;
            *rows = 0;
        }
#else
        struct winsize ws = {};
        ioctl(STDIN_FILENO, TIOCGWINSZ, &ws);
        *cols = ws.ws_col;
        *rows = ws.ws_row;
#endif
        *cols = *cols > 1 ? *cols : 160;
        *rows = *rows > 1 ? *rows : 24;
    }

    void write(const std::string &data) const override {
        size_t bytes_written = 0;
        while (bytes_written < data.length()) {
            int retval = writeOutput(data.c_str() + bytes_written, data.length() - bytes_written);
            if (retval < 0) {
                throw IOError("could not write data");
            }
            bytes_written += static_cast<size_t>(retval);
        }
    }

protected:
#ifdef _WIN32
    DWORD _console_mode = 0;
    bool _console_mode_saved = false;
    DWORD _output_mode = 0;
    bool _output_mode_saved = false;

    // Reads up to `len` bytes. On a console the Virtual Terminal engine emits
    // escape sequences for special keys, but ReadFile may hand them back one
    // byte at a time. If the first byte is ESC, keep draining pending input for
    // a short while so the whole sequence is returned in a single call, which
    // is what the Key constants expect.
    int readInput(char *buf, size_t len) const {
        HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
        DWORD read_bytes = 0;
        if (!ReadFile(handle, buf, static_cast<DWORD>(len), &read_bytes, nullptr)) return -1;

        size_t total = read_bytes;
        if (total == 1 && static_cast<unsigned char>(buf[0]) == 0x1b) {
            while (total < len && WaitForSingleObject(handle, 20) == WAIT_OBJECT_0) {
                DWORD more = 0;
                if (!ReadFile(handle, buf + total, static_cast<DWORD>(len - total), &more, nullptr) || more == 0) break;
                total += more;
            }
        }
        return static_cast<int>(total);
    }

    int writeOutput(const char *buf, size_t len) const {
        DWORD written = 0;
        if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), buf, static_cast<DWORD>(len), &written, nullptr)) return -1;
        return static_cast<int>(written);
    }

    static bool isInterrupted() { return false; }

    void enableVirtualTerminalProcessing() {
        HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
        if (GetConsoleMode(handle, &_output_mode)) {
            _output_mode_saved = true;
            SetConsoleMode(handle, _output_mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }

    void restoreConsoleMode() const {
        if (_output_mode_saved) SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), _output_mode);
    }

    void enterRawMode() {
        HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
        if (!GetConsoleMode(handle, &_console_mode)) {
            _console_mode_saved = false;
            return;
        }
        _console_mode_saved = true;
        DWORD mode = _console_mode;
        mode &= ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT | ENABLE_MOUSE_INPUT
            | ENABLE_WINDOW_INPUT);
        mode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
        if (!SetConsoleMode(handle, mode)) {
            // Windows versions older than 10 1607 do not know the virtual
            // terminal input flag, fall back to plain raw mode.
            mode &= ~static_cast<DWORD>(ENABLE_VIRTUAL_TERMINAL_INPUT);
            SetConsoleMode(handle, mode);
        }
    }

    void exitRawMode() const {
        if (_console_mode_saved) SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), _console_mode);
    }
#else
    struct termios _term{};

    int readInput(char *buf, size_t len) const { return static_cast<int>(::read(STDIN_FILENO, buf, len)); }

    int writeOutput(const char *buf, size_t len) const {
        return static_cast<int>(::write(STDOUT_FILENO, buf, len));
    }

    static bool isInterrupted() { return errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK; }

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
#endif

}; /* End of class StandardIO */


class DummyIO : public IO {
public:
    Key getKey() override { return Key::Enter; }

    char getChar() override { return 'a'; }

    void write([[maybe_unused]] const std::string &buf) const override {}
}; /* End of class DummyIO */

}   // namespace cmdly

#endif /* !CMDLY_IO_H */

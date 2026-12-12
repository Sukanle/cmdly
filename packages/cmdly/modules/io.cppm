/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module;

#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <cerrno>

export module skl.cmdly:io;

import std.compat;
import :exception;
import :key;
import :key_decoder;

export namespace skl::cmdly {

/**
 * Terminal transport for the line editor.
 *
 * ## Error policy
 *
 * IO keeps recoverable conditions out of the exception path and limits
 * exceptions to failures that make the transport unusable:
 *
 * - `getKey()`: EOF or a failed read(2) returns `Key::EndOfFile`. That value is
 *   the end-of-input sentinel, not an error and not an exception.
 * - `getChar()`: EOF or a failed read(2) returns `static_cast<char>(-1)`.
 * - `getWindowSize()`: has no error channel. Implementations must return a
 *   usable fallback when the kernel reports nothing (`StandardIO` uses 160x24).
 * - `write()`: the only fatal path. A failed write(2) throws `IOError` carrying
 *   the `errno` in `std::error_code` (system category); partial writes are
 *   retried, so data is never silently truncated.
 *
 * `beginSession()` / `endSession()` switch the terminal into raw mode (and
 * bracketed paste) for one interactive edit; `isInteractive()` reports whether
 * the streams are terminals at all. A non-interactive stream is read without
 * raw mode, prompts or ANSI editing sequences.
 *
 * `IOError` derives from `CmdlyError`, which exposes both
 * `std::error_code code()` and the human-readable `what()`. `code()` is the
 * machine-readable identity; `what()` is for logs and terminal output. Both
 * exceptions may cross `Terminal::readLine()` / `writeText()` and are meant to
 * be handled at the application boundary.
 */
class IO {
public:
    virtual ~IO() = default;
    virtual void beginSession() {}
    virtual void endSession() noexcept {}
    [[nodiscard]] virtual bool isInteractive() const { return true; }
    virtual Key getKey() = 0;
    virtual char getChar() = 0;
    virtual void write(const std::string &data) const = 0;
    virtual void getWindowSize(std::size_t *cols, std::size_t *rows) const = 0;

    const IO &operator<<(const Key &key) const {
        write(key.str());
        return *this;
    }

    const IO &operator<<(const std::string &s) const {
        write(s);
        return *this;
    }

    const IO &operator<<(const std::uint32_t v) const {
        write(std::to_string(v));
        return *this;
    }
}; /* End of class IO */

class StandardIO : public IO {
public:
    explicit StandardIO(const int input_fd = STDIN_FILENO, const int output_fd = STDOUT_FILENO)
        : input_fd_(input_fd)
        , output_fd_(output_fd) {}

    ~StandardIO() override { StandardIO::endSession(); }
    StandardIO(const StandardIO &) = delete;
    StandardIO &operator=(const StandardIO &) = delete;

    [[nodiscard]] bool isInteractive() const override { return ::isatty(input_fd_) && ::isatty(output_fd_); }

    void beginSession() override {
        if (!isInteractive()) return;
        if (session_depth_++ != 0) {
            return;
        }
        if (::tcgetattr(input_fd_, &original_) != 0) {
            --session_depth_;
            throw IOError(systemError(), "could not read terminal attributes");
        }
        auto raw = original_;
        raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
        raw.c_oflag |= OPOST | ONLCR;
        raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
        raw.c_cflag |= CS8;
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        if (::tcsetattr(input_fd_, TCSANOW, &raw) != 0) {
            --session_depth_;
            throw IOError(systemError(), "could not enable raw terminal mode");
        }
        raw_enabled_ = true;
        try {
            write("\033[?2004h");
        } catch (...) {
            const bool restored = restoreTerminal();
            --session_depth_;
            if (!restored) {
                // Record or report terminal restoration failure.
            }
            throw;
        }
    }

    void endSession() noexcept override {
        if (session_depth_ == 0) {
            return;
        }
        if (--session_depth_ == 0 && raw_enabled_) {
            const bool restored = restoreTerminal();
            if (!restored) {
                // Record or report terminal restoration failure.
            }
        }
    }

    Key getKey() override {
        SessionGuard guard(*this);
        for (;;) {
            if (decoder_.hasKey()) {
                return decoder_.nextKey();
            }
            unsigned char byte = 0;
            const auto result =
                readByte(byte, decoder_.pasting() ? -1 : (decoder_.pending() ? escape_timeout_ms_ : -1));
            if (result != ReadResult::Byte) {
                if (decoder_.pending() || (result == ReadResult::EndOfFile && decoder_.pasting())) {
                    decoder_.flush();
                    if (decoder_.hasKey()) return decoder_.nextKey();
                }
                if (result == ReadResult::EndOfFile) return Key::EndOfFile;
                continue;
            }
            decoder_.feed(byte);
        }
    }

    char getChar() override {
        SessionGuard guard(*this);
        unsigned char value = 0;
        return readByte(value, -1) == ReadResult::Byte ? static_cast<char>(value) : static_cast<char>(-1);
    }

    void getWindowSize(std::size_t *cols, std::size_t *rows) const override {
        struct winsize ws = {};
        (void)::ioctl(input_fd_, TIOCGWINSZ, &ws);
        *cols = ws.ws_col > 1 ? ws.ws_col : 160;
        *rows = ws.ws_row > 1 ? ws.ws_row : 24;
    }

    void write(const std::string &data) const override {
        if (!safeWrite(data.data(), data.size())) {
            throw IOError(systemError(), "could not write data");
        }
    }

private:
    enum class ReadResult {
        Byte,
        Timeout,
        EndOfFile
    };

    static std::error_code systemError() { return std::error_code(errno, std::system_category()); }

    class SessionGuard {
    public:
        explicit SessionGuard(StandardIO &io)
            : io_(io) {
            io_.beginSession();
        }
        ~SessionGuard() { io_.endSession(); }

    private:
        StandardIO &io_;
    }; /* End of class SessionGuard */

    ReadResult readByte(unsigned char &value, const int timeout_ms) const {
        for (;;) {
            struct pollfd pfd = {.fd = input_fd_, .events = POLLIN, .revents = 0};
            const int ready = ::poll(&pfd, 1, timeout_ms);
            if (ready == 0) {
                return ReadResult::Timeout;
            }
            if (ready < 0) {
                if (errno == EINTR) {
                    continue;
                }
                throw IOError(systemError(), "could not poll terminal input");
            }
            const auto count = ::read(input_fd_, &value, 1);
            if (count == 1) {
                return ReadResult::Byte;
            }
            if (count == 0) {
                return ReadResult::EndOfFile;
            }
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            throw IOError(systemError(), "could not read terminal input");
        }
    }

    bool safeWrite(const char *data, const std::size_t size) const noexcept {
        std::size_t written = 0;
        while (written < size) {
            const auto count = ::write(output_fd_, data + written, size - written);
            if (count < 0 && errno == EINTR) {
                continue;
            }
            if (count <= 0) {
                return false;
            }
            written += static_cast<std::size_t>(count);
        }
        return true;
    }

    bool restoreTerminal() noexcept {
        const bool paste_disabled = safeWrite("\033[?2004l", 8);
        const bool attributes_restored = (::tcsetattr(input_fd_, TCSANOW, &original_) == 0);

        decoder_.reset();
        raw_enabled_ = !attributes_restored;

        return paste_disabled && attributes_restored;
    }

    KeyDecoder decoder_;
    int input_fd_;
    int output_fd_;
    struct termios original_{};
    unsigned session_depth_ = 0;
    bool raw_enabled_ = false;
    static constexpr int escape_timeout_ms_ = 35;
}; /* End of class StandardIO */

class DummyIO : public IO {
public:
    Key getKey() override { return Key::Enter; }

    char getChar() override { return 'a'; }

    void write(const std::string &) const override {}
}; /* End of class DummyIO */

}   // namespace skl::cmdly

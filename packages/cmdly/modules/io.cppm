/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module;

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <cstdio>
#  ifndef STDIN_FILENO
#    define STDIN_FILENO 0
#  endif
#  ifndef STDOUT_FILENO
#    define STDOUT_FILENO 1
#  endif
#else
#  include <cerrno>
#  include <poll.h>
#  include <sys/ioctl.h>
#  include <termios.h>
#  include <unistd.h>
#endif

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
 * On POSIX the terminal is driven through `termios`, `poll` and ANSI escape
 * sequences. On Windows `StandardIO` uses the Win32 console API instead: the
 * raw mode equivalent is `SetConsoleMode`, reading and writing go through
 * `ReadFile` / `WriteFile`, and virtual terminal processing keeps the same
 * escape sequences working.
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

    /**
     * Writes one formatted message.
     *
     * Equivalent to `write(std::format(format, args...))`, so the format string
     * is checked at compile time and any type with a fmt formatter can be
     * written directly:
     *
     *   io.print("{} {} at {:03}", key, style, row);
     */
    template<typename... Args>
    void print(std::format_string<Args...> format, Args &&...args) const {
        write(std::format(format, std::forward<Args>(args)...));
    }
}; /* End of class IO */

class StandardIO : public IO {
public:
    explicit StandardIO(const int input_fd = STDIN_FILENO, const int output_fd = STDOUT_FILENO)
        : input_fd_(input_fd)
        , output_fd_(output_fd) {
#ifdef _WIN32
        enableVirtualTerminalOutput();
#endif
    }

    ~StandardIO() override {
        StandardIO::endSession();
#ifdef _WIN32
        restoreVirtualTerminalOutput();
#endif
    }

    StandardIO(const StandardIO &) = delete;
    StandardIO &operator=(const StandardIO &) = delete;

    [[nodiscard]] bool isInteractive() const override {
#ifdef _WIN32
        DWORD mode = 0;
        return ::GetConsoleMode(::GetStdHandle(STD_INPUT_HANDLE), &mode) != 0
            && ::GetConsoleMode(::GetStdHandle(STD_OUTPUT_HANDLE), &mode) != 0;
#else
        return ::isatty(input_fd_) && ::isatty(output_fd_);
#endif
    }

    void beginSession() override {
        if (!isInteractive()) return;
        if (session_depth_++ != 0) {
            return;
        }
        try {
            enableRawMode();
            raw_enabled_ = true;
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
            if (result != ReadResult::BYTE) {
                if (decoder_.pending() || (result == ReadResult::ENDOFFILE && decoder_.pasting())) {
                    decoder_.flush();
                    if (decoder_.hasKey()) return decoder_.nextKey();
                }
                if (result == ReadResult::ENDOFFILE) return Key::EndOfFile;
                continue;
            }
            decoder_.feed(byte);
        }
    }

    char getChar() override {
        SessionGuard guard(*this);
        unsigned char value = 0;
        return readByte(value, -1) == ReadResult::BYTE ? static_cast<char>(value) : static_cast<char>(-1);
    }

    void getWindowSize(std::size_t *cols, std::size_t *rows) const override {
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO info = {};
        if (::GetConsoleScreenBufferInfo(::GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
            *cols = static_cast<std::size_t>(info.srWindow.Right - info.srWindow.Left + 1);
            *rows = static_cast<std::size_t>(info.srWindow.Bottom - info.srWindow.Top + 1);
        } else {
            *cols = 0;
            *rows = 0;
        }
#else
        struct winsize ws = {};
        (void)::ioctl(input_fd_, TIOCGWINSZ, &ws);
        *cols = ws.ws_col;
        *rows = ws.ws_row;
#endif
        *cols = *cols > 1 ? *cols : 160;
        *rows = *rows > 1 ? *rows : 24;
    }

    void write(const std::string &data) const override {
        if (!safeWrite(data.data(), data.size())) {
            throw IOError(systemError(), "could not write data");
        }
    }

private:
    enum class ReadResult {
        BYTE,
        TIMEOUT,
        ENDOFFILE,
    };

    static std::error_code systemError() {
#ifdef _WIN32
        return std::error_code(static_cast<int>(::GetLastError()), std::system_category());
#else
        return std::error_code(errno, std::system_category());
#endif
    }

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

#ifdef _WIN32
    // The console needs virtual terminal sequences for colours, cursor motion
    // and bracketed paste. Enable output processing for the lifetime of the
    // object, because the Terminal writes styles outside an editing session.
    void enableVirtualTerminalOutput() {
        HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
        if (!::GetConsoleMode(handle, &original_output_mode_)) {
            return;
        }
        output_mode_saved_ = true;
        ::SetConsoleMode(handle, original_output_mode_ | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }

    void restoreVirtualTerminalOutput() const {
        if (output_mode_saved_) {
            ::SetConsoleMode(::GetStdHandle(STD_OUTPUT_HANDLE), original_output_mode_);
        }
    }

    // Raw mode equivalent: no echo, no line buffering, no Ctrl+C translation,
    // so the decoder sees every key as a byte (or an escape sequence).
    void enableRawMode() {
        HANDLE handle = ::GetStdHandle(STD_INPUT_HANDLE);
        if (!::GetConsoleMode(handle, &original_input_mode_)) {
            throw IOError(systemError(), "could not read console mode");
        }
        input_mode_saved_ = true;
        DWORD mode = original_input_mode_;
        mode &= ~(
            ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);
        mode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
        if (!::SetConsoleMode(handle, mode)) {
            // Windows versions before 10 1607 do not know the virtual terminal
            // input flag; fall back to plain raw mode.
            mode &= ~static_cast<DWORD>(ENABLE_VIRTUAL_TERMINAL_INPUT);
            if (!::SetConsoleMode(handle, mode)) {
                throw IOError(systemError(), "could not enable raw console mode");
            }
        }
    }

    ReadResult readByte(unsigned char &value, const int timeout_ms) const {
        HANDLE handle = ::GetStdHandle(STD_INPUT_HANDLE);
        if (timeout_ms >= 0) {
            const DWORD state = ::WaitForSingleObject(handle, static_cast<DWORD>(timeout_ms));
            if (state == WAIT_TIMEOUT) {
                return ReadResult::Timeout;
            }
            if (state == WAIT_FAILED) {
                throw IOError(systemError(), "could not wait for console input");
            }
        }
        DWORD count = 0;
        if (!::ReadFile(handle, &value, 1, &count, nullptr) || count == 0) {
            // A closed console or pipe reports an error, a closed file a
            // zero-length read; both mean end of input, not a failure.
            return ReadResult::EndOfFile;
        }
        return ReadResult::Byte;
    }

    bool safeWrite(const char *data, const std::size_t size) const noexcept {
        HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
        std::size_t written = 0;
        while (written < size) {
            DWORD count = 0;
            if (!::WriteFile(handle, data + written, static_cast<DWORD>(size - written), &count, nullptr)
                || count == 0) {
                return false;
            }
            written += static_cast<std::size_t>(count);
        }
        return true;
    }

    bool restoreTerminal() noexcept {
        const bool paste_disabled = safeWrite("\033[?2004l", 8);
        const bool mode_restored =
            !input_mode_saved_ || ::SetConsoleMode(::GetStdHandle(STD_INPUT_HANDLE), original_input_mode_) != 0;

        decoder_.reset();
        raw_enabled_ = !mode_restored;

        return paste_disabled && mode_restored;
    }

    DWORD original_input_mode_ = 0;
    bool input_mode_saved_ = false;
    DWORD original_output_mode_ = 0;
    bool output_mode_saved_ = false;
#else
    void enableRawMode() {
        if (::tcgetattr(input_fd_, &original_) != 0) {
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
            throw IOError(systemError(), "could not enable raw terminal mode");
        }
    }

    ReadResult readByte(unsigned char &value, const int timeout_ms) const {
        for (;;) {
            struct pollfd pfd = {.fd = input_fd_, .events = POLLIN, .revents = 0};
            const int ready = ::poll(&pfd, 1, timeout_ms);
            if (ready == 0) {
                return ReadResult::TIMEOUT;
            }
            if (ready < 0) {
                if (errno == EINTR) {
                    continue;
                }
                throw IOError(systemError(), "could not poll terminal input");
            }
            const auto count = ::read(input_fd_, &value, 1);
            if (count == 1) {
                return ReadResult::BYTE;
            }
            if (count == 0) {
                return ReadResult::ENDOFFILE;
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

    struct termios original_{};
#endif

    KeyDecoder decoder_;
    int input_fd_;
    int output_fd_;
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

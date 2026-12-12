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
 * machine-readable identity; `what()` is for logs and terminal output.
 *
 * Low-level `write()` is the only throwing entry point; the terminal's
 * `readLine()`, `readLineWithStatus()` and `run()` catch it and return
 * `std::expected<..., IOError>` instead.
 */
/**
 * The size of the terminal window in character cells.
 *
 * Values are always usable: an implementation that cannot ask the kernel
 * returns its fallback rather than zeros.
 */
struct Size {
    size_t cols;
    size_t rows;
}; /* End of struct Size */

class IO {
public:
    virtual ~IO() = default;
    virtual void beginSession() {}
    virtual void endSession() noexcept {}
    [[nodiscard]] virtual bool isInteractive() const { return true; }
    virtual Key getKey() = 0;
    virtual char getChar() = 0;
    virtual void write(const std::string &data) const = 0;

    /// Returns the window size; implementations fall back to a usable value.
    [[nodiscard]] virtual Size getWindowSize() const = 0;

    /**
     * Writes one formatted message.
     *
     * Equivalent to `write(std::format(format, args...))`, so the format string
     * is checked at compile time and any type with a std::formatter can be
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
    explicit StandardIO(const int input_fd = STDIN_FILENO, const int output_fd = STDOUT_FILENO);

    ~StandardIO() override;

    StandardIO(const StandardIO &) = delete;
    StandardIO &operator=(const StandardIO &) = delete;

    [[nodiscard]] bool isInteractive() const override;

    void beginSession() override;
    void endSession() noexcept override;

    Key getKey() override;

    char getChar() override;

    [[nodiscard]] Size getWindowSize() const override;

    void write(const std::string &data) const override;

private:
    enum class ReadResult {
        BYTE,
        TIMEOUT,
        ENDOFFILE,
    };

    void enableRawMode();
    bool restoreTerminal() noexcept;
    [[nodiscard]] ReadResult readByte(unsigned char &value, int timeout_ms) const;
    [[nodiscard]] bool safeWrite(const char *data, size_t size) const noexcept;

    KeyDecoder _decoder;
    int _input_fd;
    int _output_fd;
    uint32_t _session_depth = 0;
    static constexpr int _escape_timeout_ms = 35;
    bool _raw_enabled = false;

#ifdef _WIN32
    bool _input_mode_saved = false;
    bool _output_mode_saved = false;
    DWORD _original_input_mode = 0;
    DWORD _original_output_mode = 0;
#else
    struct termios _original{};
#endif
}; /* End of class StandardIO */

class DummyIO : public IO {
public:
    Key getKey() override { return Key::Enter; }

    char getChar() override { return 'a'; }

    void write(const std::string &) const override {}

    [[nodiscard]] Size getWindowSize() const override { return {.cols = 160, .rows = 24}; }
}; /* End of class DummyIO */

}   // namespace skl::cmdly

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
#  include <stdio.h>
#  ifndef STDIN_FILENO
#    define STDIN_FILENO 0
#  endif
#  ifndef STDOUT_FILENO
#    define STDOUT_FILENO 1
#  endif
#else
#  include <errno.h>
#  include <poll.h>
#  include <sys/ioctl.h>
#  include <termios.h>
#  include <unistd.h>
#endif

module skl.cmdly;

namespace {
enum class ReadResult {
    BYTE,
    TIMEOUT,
    ENDOFFILE,
};

static std::error_code systemError() {
#ifdef _WIN32
    return std::error_code(static_cast<int>(GetLastError()), std::system_category());
#else
    return std::error_code(errno, std::system_category());
#endif
}

class SessionGuard {
public:
    explicit SessionGuard(skl::cmdly::StandardIO &io)
        : io_(io) {
        io_.beginSession();
    }
    ~SessionGuard() { io_.endSession(); }

private:
    skl::cmdly::StandardIO &io_;
}; /* End of class SessionGuard */

#ifdef _WIN32
ReadResult readByte(unsigned char &value, const int timeout_ms) const {
    HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    if (timeout_ms >= 0) {
        const DWORD state = WaitForSingleObject(handle, static_cast<DWORD>(timeout_ms));
        if (state == WAIT_TIMEOUT) return ReadResult::Timeout;

        if (state == WAIT_FAILED) {
            throw IOError(systemError(), "could not wait for console input");
        }
    }
    DWORD count = 0;

    // A closed console or pipe reports an error, a closed file a
    // zero-length read; both mean end of input, not a failure.
    if (!ReadFile(handle, &value, 1, &count, nullptr) || count == 0) return ReadResult::EndOfFile;

    return ReadResult::Byte;
}

bool safeWrite(const char *data, const size_t size) const noexcept {
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    size_t written = 0;
    while (written < size) {
        DWORD count = 0;
        if (!WriteFile(handle, data + written, static_cast<DWORD>(size - written), &count, nullptr) || count == 0)
            return false;

        written += static_cast<size_t>(count);
    }
    return true;
}

#else
ReadResult readByte(int input_fd, unsigned char &value, const int timeout_ms) {
    while (true) {
        struct pollfd pfd = {.fd = input_fd, .events = POLLIN, .revents = 0};
        const int ready = poll(&pfd, 1, timeout_ms);
        if (ready == 0) return ReadResult::TIMEOUT;

        if (ready < 0) {
            if (errno == EINTR) continue;
            throw skl::cmdly::IOError(systemError(), "could not poll terminal input");
        }
        const auto count = read(input_fd, &value, 1);
        if (count == 1) return ReadResult::BYTE;

        if (count == 0) return ReadResult::ENDOFFILE;

        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;

        throw skl::cmdly::IOError(systemError(), "could not read terminal input");
    }
}

bool safeWrite(int output_fd, const char *data, const size_t size) noexcept {
    size_t written = 0;
    while (written < size) {
        const auto count = write(output_fd, data + written, size - written);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;

        written += static_cast<size_t>(count);
    }
    return true;
}
#endif
}   // namespace

namespace skl::cmdly {
// Raw mode equivalent: no echo, no line buffering, no Ctrl+C translation,
// so the decoder sees every key as a byte (or an escape sequence).
void StandardIO::enableRawMode() {
#ifdef _WIN32
    HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    if (!GetConsoleMode(handle, &_original_input_mode)) {
        throw IOError(systemError(), "could not read console mode");
    }
    _input_mode_saved = true;
    DWORD mode = _original_input_mode;
    mode &=
        ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);
    mode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
    if (!SetConsoleMode(handle, mode)) {
        // Windows versions before 10 1607 do not know the virtual terminal
        // input flag; fall back to plain raw mode.
        mode &= ~static_cast<DWORD>(ENABLE_VIRTUAL_TERMINAL_INPUT);
        if (!SetConsoleMode(handle, mode)) {
            throw IOError(systemError(), "could not enable raw console mode");
        }
    }
#else
    if (tcgetattr(_input_fd, &_original) != 0) {
        throw IOError(systemError(), "could not read terminal attributes");
    }
    auto raw = _original;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag |= OPOST | ONLCR;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cflag |= CS8;
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(_input_fd, TCSANOW, &raw) != 0) {
        throw IOError(systemError(), "could not enable raw terminal mode");
    }
#endif
}

bool StandardIO::restoreTerminal() noexcept {
    const bool paste_disabled = safeWrite(_output_fd, "\033[?2004l", 8);
    const bool mode_attributes_restored =
#ifdef _WIN32
        !_input_mode_saved || SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), _original_input_mode) != 0;

#else
        (tcsetattr(_input_fd, TCSANOW, &_original) == 0);
#endif

    _decoder.reset();
    _raw_enabled = !mode_attributes_restored;

    return paste_disabled && mode_attributes_restored;
}

StandardIO::StandardIO(const int input_fd, const int output_fd)
    : _input_fd(input_fd)
    , _output_fd(output_fd) {
#ifdef _WIN32
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleMode(handle, &_original_output_mode)) return;
    _output_mode_saved = true;
    SetConsoleMode(handle, _original_output_mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
}

StandardIO::~StandardIO() {
    StandardIO::endSession();
#ifdef _WIN32
    if (_output_mode_saved) SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), _original_output_mode);
#endif
}

bool StandardIO::isInteractive() const {
#ifdef _WIN32
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0
        && GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode) != 0;
#else
    return isatty(_input_fd) && isatty(_output_fd);
#endif
}

void StandardIO::beginSession() {
    if (!isInteractive()) return;
    if (_session_depth++ != 0) return;
    try {
        enableRawMode();
        _raw_enabled = true;
        write("\033[?2004h");
    } catch (...) {
        const bool restored = restoreTerminal();
        --_session_depth;
        // if (!restored) {
        //     // Record or report terminal restoration failure.
        // }
        throw;
    }
}

void StandardIO::endSession() noexcept {
    if (_session_depth == 0) return;
    if (--_session_depth == 0 && _raw_enabled) {
        const bool restored = restoreTerminal();
        // if (!restored) {
        //     // Record or report terminal restoration failure.
        // }
    }
}

Key StandardIO::getKey() {
    SessionGuard guard(*this);
    while (true) {
        if (const auto key = _decoder.nextKey()) return *key;
        unsigned char byte = 0;
        const auto result =
            readByte(_input_fd, byte, _decoder.pasting() ? -1 : (_decoder.pending() ? _escape_timeout_ms : -1));
        if (result != ReadResult::BYTE) {
            if (_decoder.pending() || (result == ReadResult::ENDOFFILE && _decoder.pasting())) {
                _decoder.flush();
                if (const auto key = _decoder.nextKey()) return *key;
            }
            if (result == ReadResult::ENDOFFILE) return Key::EndOfFile;
            continue;
        }
        _decoder.feed(byte);
    }
}

char StandardIO::getChar() {
    SessionGuard guard(*this);
    unsigned char value = 0;
    return readByte(_input_fd, value, -1) == ReadResult::BYTE ? static_cast<char>(value) : static_cast<char>(-1);
}

[[nodiscard]] Size StandardIO::getWindowSize() const {
    size_t cols = 0;
    size_t rows = 0;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info = {};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        cols = static_cast<size_t>(info.srWindow.Right - info.srWindow.Left + 1);
        rows = static_cast<size_t>(info.srWindow.Bottom - info.srWindow.Top + 1);
    }
#else
    struct winsize ws = {};
    (void)ioctl(_input_fd, TIOCGWINSZ, &ws);
    cols = ws.ws_col;
    rows = ws.ws_row;
#endif
    return {.cols = cols > 1 ? cols : 160, .rows = rows > 1 ? rows : 24};
}

void StandardIO::write(const std::string &data) const {
    if (!safeWrite(_output_fd, data.data(), data.size())) {
        throw IOError(systemError(), "could not write data");
    }
}

}   // namespace skl::cmdly

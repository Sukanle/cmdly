/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:exception;

import std.compat;

export namespace skl::cmdly {

/**
 * Base class for every cmdly exception.
 *
 * The exception carries an error identity in addition to the human-readable
 * what() text. The code is the machine-readable part; what() is for logs and
 * terminal output and must not be parsed.
 */
class CmdlyError : public std::runtime_error {
public:
    CmdlyError(std::error_code code, const std::string &message)
        : std::runtime_error(message)
        , _code(code) {}

    explicit CmdlyError(const std::string &message)
        : CmdlyError(std::make_error_code(std::errc::state_not_recoverable), message) {}

    [[nodiscard]] std::error_code code() const noexcept { return _code; }

private:
    std::error_code _code;
}; /* End of class CmdlyError */

/**
 * An operating-system I/O operation failed.
 *
 * The code is the errno of the failing read(2)/write(2) (system category) or
 * std::errc::io_error when the exception is built from a message only.
 */
class IOError : public CmdlyError {
public:
    IOError(std::error_code code, const std::string &message)
        : CmdlyError(code, message) {}

    explicit IOError(const std::string &message)
        : CmdlyError(std::make_error_code(std::errc::io_error), message) {}

    explicit IOError(std::error_code code)
        : CmdlyError(code, code.message()) {}
}; /* End of class IOError */

/**
 * The terminal violated the cursor-position protocol or reported an invalid
 * cursor state.
 *
 * A terminal that simply cannot answer a DSR query is not an error: IO returns
 * false and Cursor falls back to relative motion. CursorError is reserved for a
 * reply that is present but invalid (for example a 0 row or column), which is a
 * protocol error rather than an unsupported terminal.
 */
class CursorError : public CmdlyError {
public:
    CursorError(std::error_code code, const std::string &message)
        : CmdlyError(code, message) {}

    explicit CursorError(const std::string &message)
        : CmdlyError(std::make_error_code(std::errc::protocol_error), message) {}
}; /* End of class CursorError */

} /* End of namespace cmdly */

/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:exception;

import std.compat;

export namespace skl::cmdly {

/**
 * Base class of every error cmdly raises.
 *
 * `code()` is the machine-readable identity of the failure, `what()` the
 * human-readable text. A builder that only has a message falls back to
 * `std::errc::io_error`, so `code()` is never empty.
 */
class CmdlyError : public std::runtime_error {
public:
    explicit CmdlyError(const std::string &message)
        : CmdlyError(std::make_error_code(std::errc::io_error), message) {}

    CmdlyError(std::error_code code, const std::string &message)
        : std::runtime_error(message)
        , _code(code) {}

    [[nodiscard]] std::error_code code() const { return _code; }

private:
    std::error_code _code;
}; /* End of class CmdlyError */

class IOError : public CmdlyError {
public:
    using CmdlyError::CmdlyError;
}; /* End of class IOError */

class CursorError : public CmdlyError {
public:
    explicit CursorError(const std::string &message)
        : CmdlyError(std::make_error_code(std::errc::protocol_error), message) {}

    CursorError(std::error_code code, const std::string &message)
        : CmdlyError(code, message) {}
}; /* End of class CursorError */

} /* End of namespace skl::cmdly */

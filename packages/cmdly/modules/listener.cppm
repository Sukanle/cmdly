/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:listener;

import std.compat;
import :key;
import :line;
import :cursor;

namespace {}   // namespace


export namespace skl::cmdly {

class Terminal;

template<typename... Args>
class Listener {
public:
    enum class Status : uint8_t {
        OK,
        CONTINUE,
        BREAK,
    };

    Listener() noexcept = default;
    Listener(const Listener &) noexcept = delete;
    Listener &operator=(const Listener &) noexcept = delete;
    Listener(Listener &&) noexcept = default;
    Listener &operator=(Listener &&) noexcept = default;
    virtual ~Listener() noexcept = default;
    virtual Status invoke(Args... args) = 0;
    using FunctionType = std::move_only_function<Status(Args... args)>;
}; /* End of class Listener */

template<typename... Args>
class ListenerFnWrap : public Listener<Args...> {
public:
    using Base = Listener<Args...>;

    template<class F>
        requires(!std::same_as<std::remove_cvref_t<F>, ListenerFnWrap>)
             && std::constructible_from<typename Base::FunctionType, F>
    explicit ListenerFnWrap(F &&handler)
        : _handler(std::forward<F>(handler)) {}

    typename Base::Status invoke(Args... args) override { return _handler(std::forward<Args>(args)...); }

private:
    typename Base::FunctionType _handler;
};

using KeyPressed = Listener<const Key &, Line &, Cursor &, Terminal &>;
using KeyPressedFnWrap = ListenerFnWrap<const Key &, Line &, Cursor &, Terminal &>;
using LineChanged = Listener<const std::string &, Line &, Cursor &, Terminal &>;
using LineChangedFnWrap = ListenerFnWrap<const std::string &, Line &, Cursor &, Terminal &>;
using LineEntered = Listener<const std::string &, Terminal &>;
using LineEnteredFnWrap = ListenerFnWrap<const std::string &, Terminal &>;

}   // namespace skl::cmdly

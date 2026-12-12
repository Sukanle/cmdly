/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:listener;

import std.compat;
import :line;
import :cursor;

export namespace skl::cmdly {

class Terminal;

template<typename... Args>
class Listener {
public:
    enum class Status {
        OK,
        CONTINUE,
        BREAK,
    };

    virtual ~Listener() = default;
    virtual Status invoke(Args... args) = 0;
    using FunctionType = std::move_only_function<Status(Args... args)>;
}; /* End of class Listener */

template<typename... Args>
class ListenerFunctionWrapper : public Listener<Args...> {
public:
    explicit ListenerFunctionWrapper(typename Listener<Args...>::FunctionType handler)
        : _handler(std::move(handler)) {}

    typename Listener<Args...>::Status invoke(Args... args) override { return _handler(std::forward<Args>(args)...); }

private:
    typename Listener<Args...>::FunctionType _handler;
}; /* End of class ListenerFunctionWrapper */

using KeyPressedListener = Listener<const Key &, Line &, Cursor &, Terminal &>;
using KeyPressedListenerFunctionWrapper = ListenerFunctionWrapper<const Key &, Line &, Cursor &, Terminal &>;
using LineChangedListener = Listener<const std::string &, Line &, Cursor &, Terminal &>;
using LineChangedListenerFunctionWrapper = ListenerFunctionWrapper<const std::string &, Line &, Cursor &, Terminal &>;
using LineEnteredListener = Listener<const std::string &, Terminal &>;
using LineEnteredListenerFunctionWrapper = ListenerFunctionWrapper<const std::string &, Terminal &>;

}   // namespace skl::cmdly

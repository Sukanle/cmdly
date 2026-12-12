/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:string;

import std.compat;

export namespace skl::cmdly::string {

template<typename T>
inline void format_helper(std::ostringstream &oss, std::string_view &str, const T &value) {
    const std::size_t openBracket = str.find('{');
    if (openBracket == std::string::npos) {
        return;
    }
    const std::size_t closeBracket = str.find('}', openBracket + 1);
    if (closeBracket == std::string::npos) {
        return;
    }
    oss << str.substr(0, openBracket) << value;
    str = str.substr(closeBracket + 1);
}

template<typename... Targs>
inline std::string format(std::string_view str, Targs... args) {
    std::ostringstream oss;
    (format_helper(oss, str, args), ...);
    oss << str;
    return oss.str();
}

inline std::string replace(const std::string &s, const std::string &search, const std::string &replace) {
    return std::regex_replace(s, std::regex(search), replace);
}

inline std::string &ltrim(std::string &s, const char *t = " \t\n\r") {
    s.erase(0, s.find_first_not_of(t));
    return s;
}

inline std::string &rtrim(std::string &s, const char *t = " \t\n\r") {
    s.erase(s.find_last_not_of(t) + 1);
    return s;
}

inline std::string &trim(std::string &s, const char *t = " \t\n\r") { return ltrim(rtrim(s, t), t); }

}   // namespace skl::cmdly::string

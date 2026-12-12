/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:highlighter;

import std.compat;
import :style;

export namespace skl::cmdly {

struct HighlightSpan {
    std::size_t start;
    std::size_t length;
    TextStyle style;
}; /* End od struct HighlightSpan */

using Highlighter = std::function<std::vector<HighlightSpan>(const std::string &)>;

namespace highlighters {

std::vector<HighlightSpan> none(const std::string &) { return {}; }

std::vector<HighlightSpan> python(const std::string &input);
std::vector<HighlightSpan> bash(const std::string &input);

} /* End of namespace highlighters */
}   // namespace skl::cmdly

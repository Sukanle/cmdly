/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:line_renderer;

import std.compat;
import :io;
import :highlighter;
import :style;
import :utf8;

export namespace skl::cmdly {

class LineRenderer {
public:
    explicit LineRenderer(const std::shared_ptr<IO> &io);

    void redraw(const std::string &prompt, const std::string &content, const TextStyle &prompt_style,
        const TextStyle &content_style, size_t cursor_offset, const std::string &suggestion = "",
        const std::vector<HighlightSpan> &highlights = {});

    void moveToOffset(const std::string &prompt, const std::string &content, size_t cursor_offset);

    void rebase();

    [[nodiscard]] size_t row() const;

    [[nodiscard]] size_t col() const;

private:
    std::shared_ptr<IO> _io;
    size_t _columns = 80;
    size_t _cursor_row = 0;
    size_t _cursor_col = 0;
    size_t _end_row = 0;
    TextStyle _last_prompt_style;
    TextStyle _last_content_style;
    std::string _last_suggestion;
    std::vector<HighlightSpan> _last_highlights;

    [[nodiscard]] size_t textCells(const std::string &text, size_t length, size_t cells) const;

    void appendText(std::string &output, const std::string &text, size_t &column) const;

    void moveTo(size_t row, size_t column);
}; /* End of class LineRenderer */

}   // namespace skl::cmdly

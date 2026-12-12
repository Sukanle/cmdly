/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace skl::cmdly {

LineRenderer::LineRenderer(const std::shared_ptr<IO> &io)
    : _io(io) {}

void LineRenderer::redraw(const std::string &prompt, const std::string &content, const TextStyle &prompt_style,
    const TextStyle &content_style, const size_t cursor_offset, const std::string &suggestion,
    const std::vector<HighlightSpan> &highlights) {
    if (!_io) return;

    _columns = std::max<size_t>(_io->getWindowSize().cols, 1);
    _last_prompt_style = prompt_style;
    _last_content_style = content_style;
    _last_suggestion = suggestion;
    _last_highlights = highlights;

    std::string output = "\r";
    if (_cursor_row > 0) output += "\033[" + std::to_string(_cursor_row) + "A";

    output += "\033[J";

    size_t column = 0;
    output += prompt_style.str();
    appendText(output, prompt, column);
    output += std::string(Color::TERMINATOR);
    size_t offset = 0;
    for (const auto &span : highlights) {
        if (span.start < offset
            || span.start > content.size()
            || span.length > content.size() - span.start
            || utf8::alignCluster(content, span.start) != span.start
            || utf8::alignCluster(content, span.start + span.length) != span.start + span.length)
            continue;
        output += content_style.str();
        appendText(output, content.substr(offset, span.start - offset), column);
        output += std::string(Color::TERMINATOR);
        output += span.style.str();
        appendText(output, content.substr(span.start, span.length), column);
        output += std::string(Color::TERMINATOR);
        offset = span.start + span.length;
    }
    output += content_style.str();
    appendText(output, content.substr(offset), column);
    output += std::string(Color::TERMINATOR);
    if (!suggestion.empty()) {
        output += "\033[2m";
        appendText(output, suggestion, column);
        output += "\033[0m";
    }

    _end_row = column / _columns;
    _cursor_row = _end_row;
    _cursor_col = column % _columns;
    _io->write(output);
    moveToOffset(prompt, content, cursor_offset);
}

void LineRenderer::moveToOffset(const std::string &prompt, const std::string &content, const size_t cursor_offset) {
    if (!_io) return;
    const size_t current_columns = _io->getWindowSize().cols;
    // A zero width means the IO backend did not provide a window size.
    // Keep the last known width instead of recursively redrawing forever.
    if (current_columns > 0 && current_columns != _columns) {
        redraw(prompt, content, _last_prompt_style, _last_content_style, cursor_offset, _last_suggestion,
            _last_highlights);
        return;
    }
    const size_t prompt_cells = textCells(prompt, prompt.size(), 0);
    const size_t cells = textCells(content, cursor_offset, prompt_cells);
    moveTo(cells / _columns, cells % _columns);
}

void LineRenderer::rebase() {
    _cursor_row = 0;
    _cursor_col = 0;
    _end_row = 0;
}

size_t LineRenderer::row() const { return _cursor_row; }

size_t LineRenderer::col() const { return _cursor_col + 1; }

size_t LineRenderer::textCells(const std::string &text, const size_t length, size_t cells) const {
    const size_t limit = std::min(length, text.size());
    for (size_t i = 0; i < limit;) {
        const auto part = utf8::cluster(text, i);
        if (i + part.bytes > limit) break;

        const size_t width = part.cells;
        if (width > 0 && cells % _columns + width > _columns) cells += _columns - cells % _columns;

        cells += width;
        i += part.bytes;
    }
    return cells;
}

void LineRenderer::appendText(std::string &output, const std::string &text, size_t &column) const {
    for (size_t i = 0; i < text.size();) {
        const auto part = utf8::cluster(text, i);
        const size_t cells = part.cells;
        if (cells > 0 && column % _columns + cells > _columns) {
            output += "\r\n";
            column += _columns - column % _columns;
        }
        output.append(text, i, part.bytes);
        column += cells;
        if (cells > 0 && column % _columns == 0) output += "\r\n";

        i += part.bytes;
    }
}

void LineRenderer::moveTo(const size_t row, const size_t column) {
    if (!_io || (_cursor_row == row && _cursor_col == column)) return;

    std::string output = "\r";
    if (_cursor_row > row)
        output += "\033[" + std::to_string(_cursor_row - row) + "A";
    else if (_cursor_row < row)
        output += "\033[" + std::to_string(row - _cursor_row) + "B";

    if (column > 0) output += "\033[" + std::to_string(column + 1) + "G";

    _io->write(output);
    _cursor_row = row;
    _cursor_col = column;
}

}   // namespace skl::cmdly

/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace skl::cmdly {

Line::Line(const std::string &prompt, TextStyle prompt_style, TextStyle content_style, const std::shared_ptr<IO> &io)
    : _data(prompt)
    , _prompt(prompt)
    , _prompt_style(std::move(prompt_style))
    , _content_style(std::move(content_style))
    , _io(io)
    , _renderer(io) {
    update();
}

void Line::setPromptStyle(const TextStyle &text_style) { _prompt_style = text_style; }

void Line::setPrompt(const std::string &prompt) {
    const auto text = content();
    _prompt = prompt;
    _data = _prompt + text;
}

void Line::setContentStyle(const TextStyle &text_style) { _content_style = text_style; }

const std::string &Line::str() { return _data; }

const std::string &Line::prompt() { return _prompt; }

std::string Line::content() const { return _data.substr(_prompt.size(), _data.size()); }

size_t Line::length() const { return _data.size(); }

void Line::remove(const int index) {
    if (index < static_cast<int>(_prompt.size()) || index >= static_cast<int>(_data.size())) {
        return;
    }
    _data.erase(_data.begin() + index);
}

void Line::insert(const int index, const char c) {
    if (index < static_cast<int>(_prompt.size()) || index > static_cast<int>(_data.size())) {
        return;
    }
    _data.insert(_data.begin() + index, c);
}

void Line::insertText(const size_t offset, const std::string &text) {
    if (offset >= _prompt.size() && offset <= _data.size()) {
        _data.insert(offset, text);
    }
}

void Line::removeRange(const size_t offset, const size_t length) {
    if (offset >= _prompt.size() && offset < _data.size()) {
        _data.erase(offset, length);
    }
}

void Line::append(const char c) { _data.push_back(c); }

void Line::append(const std::string &s) { _data += s; }

void Line::setContent(const std::string &content) { _data = _prompt + content; }

void Line::setCursorOffset(const size_t offset, const bool move) {
    const auto text = content();
    _cursor_offset = utf8::alignCluster(text, std::min(offset, text.size()));
    if (move) {
        if (_suggestion_provider) {
            update();
        } else {
            _renderer.moveToOffset(_prompt, text, _cursor_offset);
        }
    }
}

size_t Line::cursorOffset() const { return _cursor_offset; }

size_t Line::cursorRow() const { return _renderer.row(); }

size_t Line::cursorCol() const { return _renderer.col(); }

void Line::rebaseToCurrentRow() { _renderer.rebase(); }

void Line::update() {
    const auto text = content();
    _suggestion = _suggestion_provider ? _suggestion_provider(text, _cursor_offset) : "";
    _renderer.redraw(_prompt, text, _prompt_style, _content_style, _cursor_offset, _suggestion,
        _highlighter ? _highlighter(text) : std::vector<HighlightSpan>{});
}

void Line::setHighlighter(Highlighter highlighter) {
    _highlighter = std::move(highlighter);
    update();
}

void Line::setSuggestionProvider(std::move_only_function<std::string(const std::string &, size_t)> provider) {
    _suggestion_provider = std::move(provider);
    update();
}

const std::string &Line::suggestion() const { return _suggestion; }

}   // namespace skl::cmdly

/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:line;

import std.compat;
import :style;
import :highlighter;
import :io;
import :line_renderer;
import :utf8;

export namespace skl::cmdly {

class Line {
public:
    Line() = default;

    Line(const std::string &prompt, TextStyle prompt_style, TextStyle content_style, const std::shared_ptr<IO> &io);

    void setPromptStyle(const TextStyle &text_style);

    void setPrompt(const std::string &prompt);

    void setContentStyle(const TextStyle &text_style);

    const std::string &str();

    const std::string &prompt();

    [[nodiscard]] std::string content() const;

    [[nodiscard]] size_t length() const;

    void remove(int index);

    void insert(int index, char c);

    void insertText(size_t offset, const std::string &text);

    void removeRange(size_t offset, size_t length);

    void append(char c);

    void append(const std::string &s);

    void setContent(const std::string &content);

    void setCursorOffset(size_t offset, bool move = true);

    [[nodiscard]] size_t cursorOffset() const;

    [[nodiscard]] size_t cursorRow() const;

    [[nodiscard]] size_t cursorCol() const;

    void rebaseToCurrentRow();

    void update();

    void setHighlighter(Highlighter highlighter);

    void setSuggestionProvider(std::move_only_function<std::string(const std::string &, size_t)> provider);

    [[nodiscard]] const std::string &suggestion() const;

protected:
    std::string _data;
    std::string _prompt;
    TextStyle _prompt_style;
    TextStyle _content_style;
    std::shared_ptr<IO> _io;
    LineRenderer _renderer{nullptr};
    size_t _cursor_offset = 0;
    std::string _suggestion;
    std::move_only_function<std::string(const std::string &, size_t)> _suggestion_provider;
    Highlighter _highlighter;
}; /* End of class Line */

}   // namespace skl::cmdly

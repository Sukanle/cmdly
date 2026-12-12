/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:terminal;

import std.compat;
import :style;
import :highlighter;
import :line;
import :cursor;
import :listener;
import :history;
import :completion;
import :exception;
import :io;

export namespace skl::cmdly {

class Terminal {
public:
    enum class ReadLineStatus {
        ACCEPTED,
        INTERRUPTED,
        ENDOFILE,
    };

    using Size = skl::cmdly::Size;

    struct ReadLineResult {
        ReadLineStatus status;
        std::string text;
    }; /* End of struct ReadLineResult */

    explicit Terminal(const std::shared_ptr<IO> &io = std::make_shared<StandardIO>(),
        const std::shared_ptr<History> &history = std::make_shared<MemoryHistory>(),
        const std::shared_ptr<Completion> &completion = std::make_shared<Completion>());

    const std::shared_ptr<IO> &io();
    const std::shared_ptr<History> &history();
    const std::shared_ptr<Completion> &completion();

    void onKeyPressed(const Key &key, const KeyPressedListener::FunctionType &handler);
    void addKeyPressedListener(const Key &key, const std::shared_ptr<KeyPressedListener> &listener);
    void removeKeyPressedListeners(const Key &key);

    void onLineChanged(const LineChangedListener::FunctionType &handler);
    void addLineChangedListener(const std::shared_ptr<LineChangedListener> &listener);
    void removeLineChangedListeners();

    void onLineEntered(const LineEnteredListener::FunctionType &handler);
    void addLineEnteredListener(const std::shared_ptr<LineEnteredListener> &listener);
    void removeLineEnteredListeners();

    void setPromptStyle(const TextStyle &style);
    [[nodiscard]] const TextStyle &getPromptStyle() const;
    void setLineStyle(const TextStyle &style);
    [[nodiscard]] const TextStyle &getLineStyle() const;
    void setCursorStyle(const CursorStyle &style);
    const CursorStyle &getCursorStyle();
    void resetStyle();
    void setAutosuggestionsEnabled(bool enabled) { _autosuggestions_enabled = enabled; }
    [[nodiscard]] bool autosuggestionsEnabled() const { return _autosuggestions_enabled; }
    void setHighlighter(Highlighter highlighter) { _highlighter = std::move(highlighter); }

    /// Runs the editor until EOF or a listener returns BREAK.
    [[nodiscard]] std::expected<void, IOError> run(const std::string &prompt);

    /// Reads one line; errors are reported instead of thrown.
    [[nodiscard]] std::expected<std::string, IOError> readLine(const std::string &prompt);

    /// Reads one line and reports whether it was accepted, interrupted or EOF.
    [[nodiscard]] std::expected<ReadLineResult, IOError> readLineWithStatus(const std::string &prompt);
    [[nodiscard]] bool endOfInput() const { return _input_eof; }
    void writeText(const std::string &text, const TextStyle &text_style = TextStyle::Default) const;

    void bell() const;
    void clearCurrentLine() const;
    void killText(const Cursor &cursor, std::size_t start, std::size_t end, bool backward);
    void yankText(const Cursor &cursor);
    [[nodiscard]] Terminal::Size getSize() const;

protected:
    std::shared_ptr<IO> _io;
    std::shared_ptr<History> _history;
    std::shared_ptr<Completion> _completion;
    std::map<Key, std::vector<std::shared_ptr<KeyPressedListener>>> _key_pressed_listeners;
    std::vector<std::shared_ptr<LineChangedListener>> _line_changed_listeners;
    std::vector<std::shared_ptr<LineEnteredListener>> _line_entered_listeners;
    TextStyle _prompt_style;
    TextStyle _line_style;
    CursorStyle _cursor_style;
    bool _input_eof = false;
    std::string _kill_buffer;
    bool _last_kill = false;
    bool _autosuggestions_enabled = true;
    Highlighter _highlighter = highlighters::none;

    void registerDefaultKeyListeners();
    void registerDefaultLineEnteredListeners();

    ReadLineResult readLineWithStatusImpl(const std::string &prompt);
    KeyPressedListener::Status handleKeyPressed(const Key &key, Line &line, Cursor &cursor);
    LineChangedListener::Status handleLineChanged(const std::string &content, Line &line, Cursor &cursor);
    LineEnteredListener::Status handleLineEntered(const std::string &content);
}; /* End of class Terminal */

}   // namespace skl::cmdly

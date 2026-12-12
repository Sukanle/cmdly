/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;
import :string;

namespace skl::cmdly {

Terminal::Terminal(const std::shared_ptr<IO> &io, const std::shared_ptr<History> &history,
    const std::shared_ptr<Completion> &completion)
    : _io(io)
    , _history(history)
    , _completion(completion) {
    registerDefaultKeyListeners();
    registerDefaultLineEnteredListeners();
}

const std::shared_ptr<IO> &Terminal::io() { return _io; }

const std::shared_ptr<History> &Terminal::history() { return _history; }

const std::shared_ptr<Completion> &Terminal::completion() { return _completion; }

void Terminal::setAutosuggestionsEnabled(const bool enabled) { _autosuggestions_enabled = enabled; }

bool Terminal::autosuggestionsEnabled() const { return _autosuggestions_enabled; }

void Terminal::setHighlighter(Highlighter highlighter) { _highlighter = std::move(highlighter); }

bool Terminal::endOfInput() const { return _input_eof; }

void Terminal::onKeyPressed(const Key &key, KeyPressedListener::FunctionType handler) {
    addKeyPressedListener(key, std::make_shared<KeyPressedListenerFunctionWrapper>(std::move(handler)));
}

void Terminal::addKeyPressedListener(const Key &key, const std::shared_ptr<KeyPressedListener> &listener) {
    _key_pressed_listeners[key].push_back(listener);
}

void Terminal::removeKeyPressedListeners(const Key &key) {
    if (_key_pressed_listeners.count(key) == 0) {
        return;
    }
    _key_pressed_listeners[key].clear();
}

void Terminal::onLineChanged(LineChangedListener::FunctionType handler) {
    addLineChangedListener(std::make_shared<LineChangedListenerFunctionWrapper>(std::move(handler)));
}

void Terminal::addLineChangedListener(const std::shared_ptr<LineChangedListener> &listener) {
    _line_changed_listeners.push_back(listener);
}

void Terminal::removeLineChangedListeners() { _line_changed_listeners.clear(); }

void Terminal::onLineEntered(LineEnteredListener::FunctionType handler) {
    addLineEnteredListener(std::make_shared<LineEnteredListenerFunctionWrapper>(std::move(handler)));
}

void Terminal::addLineEnteredListener(const std::shared_ptr<LineEnteredListener> &listener) {
    _line_entered_listeners.push_back(listener);
}

void Terminal::removeLineEnteredListeners() { _line_entered_listeners.clear(); }

void Terminal::setPromptStyle(const TextStyle &style) { _prompt_style = style; }

const TextStyle &Terminal::getPromptStyle() const { return _prompt_style; }

void Terminal::setLineStyle(const TextStyle &style) { _line_style = style; }

const TextStyle &Terminal::getLineStyle() const { return _line_style; }

void Terminal::setCursorStyle(const CursorStyle &style) {
    _cursor_style = style;
    if (_io->isInteractive()) _io->write(_cursor_style.str());
}

const CursorStyle &Terminal::getCursorStyle() { return _cursor_style; }

void Terminal::resetStyle() {
    setPromptStyle(TextStyle::Default);
    setLineStyle(TextStyle::Default);
    setCursorStyle(CursorStyle::Default);
}

std::expected<void, IOError> Terminal::run(const std::string &prompt) {
    try {
        while (true) {
            auto result = readLineWithStatusImpl(prompt);
            if (result.status == ReadLineStatus::ENDOFILE) break;
            if (result.status == ReadLineStatus::INTERRUPTED) continue;
            auto content = string::trim(result.text);
            const auto cmd_status = handleLineEntered(content);
            if (cmd_status == LineEnteredListener::Status::CONTINUE) continue;
            if (cmd_status == LineEnteredListener::Status::BREAK) break;
        }
    } catch (const IOError &error) {
        return std::unexpected(error);
    }
    return {};
}

std::expected<std::string, IOError> Terminal::readLine(const std::string &prompt) {
    auto result = readLineWithStatus(prompt);
    if (!result) return std::unexpected(result.error());
    return result->text;
}

std::expected<Terminal::ReadLineResult, IOError> Terminal::readLineWithStatus(const std::string &prompt) {
    try {
        return readLineWithStatusImpl(prompt);
    } catch (const IOError &error) {
        return std::unexpected(error);
    }
}

Terminal::ReadLineResult Terminal::readLineWithStatusImpl(const std::string &prompt) {
    if (!_io->isInteractive()) {
        if (_input_eof) return {ReadLineStatus::ENDOFILE, ""};
        std::string content;
        while (true) {
            const auto key = _io->getKey();
            if (key == Key::EndOfFile) {
                _input_eof = true;
                break;
            }
            if (key == Key::Enter || key == Key('\n')) break;
            if (key.isPrintable()) content += key.text().empty() ? std::string(1, key.code()) : key.text();
        }
        _history->insert(content);
        _history->rewind();
        if (_input_eof && content.empty()) return {ReadLineStatus::ENDOFILE, ""};
        return {ReadLineStatus::ACCEPTED, content};
    }

    // Keep raw mode active throughout the interactive edit, even if a listener throws.
    struct SessionScope {
        IO &io;
        explicit SessionScope(IO &value)
            : io(value) {
            io.beginSession();
        }
        ~SessionScope() { io.endSession(); }
    } session(*_io);
    Line line(prompt, _prompt_style, _line_style, _io);
    line.setHighlighter(_highlighter);
    Cursor cursor(line, _io);
    std::string content;
    bool searching = false;
    std::string search_query;
    std::string saved_content;
    size_t saved_offset = 0;
    size_t search_index = 0;

    line.setSuggestionProvider([&](const std::string &text, const size_t offset) {
        if (!_autosuggestions_enabled || searching || text.empty() || offset != text.size()) return std::string{};
        for (const auto &entry : _history->lines())
            if (entry.size() > text.size() && entry.starts_with(text)) return entry.substr(text.size());

        return std::string{};
    });

    const auto refreshSearch = [&]() {
        const bool found = search_index < _history->length();
        const std::string search_prompt =
            std::string(found ? "(reverse-i-search)`" : "(failed reverse-i-search)`") + search_query + "': ";
        line.setPrompt(search_prompt);
        line.setContent(found ? _history->lines()[search_index] : "");
        line.setCursorOffset(line.content().size(), false);
        line.update();
    };

    const auto finishSearch = [&](const bool accept) {
        searching = false;
        const std::string selected = line.content();
        line.setPrompt(prompt);
        line.setContent(accept && search_index < _history->length() ? selected : saved_content);
        line.setCursorOffset(accept && search_index < _history->length() ? line.content().size() : saved_offset, false);
        line.update();
        _history->rewind();
    };

    for (;;) {
        auto key = _io->getKey();
        const bool is_kill =
            key == Key::Ctrl('w') || key == Key::Ctrl('u') || key == Key::Ctrl('k') || key == Key::Alt('d');
        if (!is_kill) _last_kill = false;
        if (key != Key::Tab) _completion->resetTabCounter();

        if (key == Key::Ctrl('c')) {
            line.setSuggestionProvider({});
            writeText("^C\n");
            _history->rewind();
            return {ReadLineStatus::INTERRUPTED, ""};
        }
        if (key == Key::EndOfFile) {
            line.setSuggestionProvider({});
            writeText("\n");
            _input_eof = true;
            _history->rewind();
            return {ReadLineStatus::ENDOFILE, ""};
        }

        if (key.isPaste()) {
            if (searching) finishSearch(false);
            if (!key.text().empty()) {
                cursor.putText(key.text());
                _history->rewind();
                content = line.content();
                if (handleLineChanged(content, line, cursor) == LineChangedListener::Status::BREAK) break;
            }
            continue;
        }

        if (searching) {
            if (key == Key::Ctrl('r')) {
                const size_t next = search_index < _history->length() ? _history->find(search_query, search_index + 1)
                                                                      : _history->length();
                if (next < _history->length() && next != search_index) {
                    search_index = next;
                    refreshSearch();
                } else
                    bell();

                continue;
            }
            if (key == Key::Backspace) {
                if (!search_query.empty()) {
                    search_query.erase(utf8::previous(search_query, search_query.size()));
                    search_index = _history->find(search_query);
                    refreshSearch();
                } else
                    bell();

                continue;
            }
            if (key == Key::Esc || key == Key::Ctrl('g') || key == Key::Ctrl('c')) {
                finishSearch(false);
                continue;
            }
            if (key == Key::Enter
                || key == Key::ArrowLeft
                || key == Key::ArrowRight
                || key == Key::Home
                || key == Key::End) {
                finishSearch(true);
                if (key != Key::Enter) continue;
            } else if (key.isPrintable()) {
                const std::string text = key.text().empty() ? std::string(1, key.code()) : key.text();
                search_query += text;
                search_index = _history->find(search_query);
                refreshSearch();
                continue;
            } else {
                bell();
                continue;
            }
        } else if (key == Key::Ctrl('r')) {
            searching = true;
            saved_content = line.content();
            saved_offset = line.cursorOffset();
            search_query.clear();
            search_index = _history->find(search_query);
            refreshSearch();
            continue;
        }

        if (key == Key::Ctrl('d')) {
            if (line.content().empty()) {
                writeText("\n");
                _input_eof = true;
                _history->rewind();
                return {ReadLineStatus::ENDOFILE, ""};
            }
            if (line.cursorOffset() == line.content().size())
                bell();
            else {
                cursor.deleteChar();
                content = line.content();
                if (handleLineChanged(content, line, cursor) == LineChangedListener::Status::BREAK) break;
            }
            continue;
        }

        if (!searching
            && (key == Key::ArrowRight || key == Key::End)
            && line.cursorOffset() == line.content().size()
            && !line.suggestion().empty()) {
            cursor.putText(line.suggestion());
            content = line.content();
            if (handleLineChanged(content, line, cursor) == LineChangedListener::Status::BREAK) break;
            continue;
        }

        if (key == Key::Enter) line.setSuggestionProvider({});

        const auto key_status = handleKeyPressed(key, line, cursor);
        if (key_status == KeyPressedListener::Status::CONTINUE) {
            if (content != line.content()) {
                content = line.content();
                if (handleLineChanged(content, line, cursor) == LineChangedListener::Status::BREAK) break;
            }
            continue;
        }
        if (key_status == KeyPressedListener::Status::BREAK) break;

        if (key.isPrintable()) {
            if (!key.text().empty())
                cursor.putText(key.text());
            else
                cursor.putChar(key.code());

            if (_history->isManipulated()) _history->rewind();
        }

        if (content == line.content()) continue;

        content = line.content();
        const auto line_status = handleLineChanged(content, line, cursor);
        if (line_status == LineChangedListener::Status::CONTINUE) continue;
        if (line_status == LineChangedListener::Status::BREAK) break;
    }

    content = line.content();
    _history->insert(content);
    _history->rewind();

    return {ReadLineStatus::ACCEPTED, content};
}

void Terminal::writeText(const std::string &text, const TextStyle &text_style) const {
    if (text_style == TextStyle::Default || !_io->isInteractive()) {
        _io->write(text);
        return;
    }
    _io->print("{}{}\033[m", text_style.str(), text);
}

void Terminal::bell() const { _io->write("\a"); }

void Terminal::clearCurrentLine() const { _io->write("\033[K"); }

void Terminal::killText(const Cursor &cursor, const size_t start, const size_t end, const bool backward) {
    const auto removed = cursor.removeText(start, end);
    if (removed.empty()) return;
    if (!_last_kill)
        _kill_buffer = removed;
    else if (backward)
        _kill_buffer.insert(0, removed);
    else
        _kill_buffer += removed;
    _last_kill = true;
}

void Terminal::yankText(const Cursor &cursor) {
    if (!_kill_buffer.empty()) cursor.putText(_kill_buffer);
}

Terminal::Size Terminal::getSize() const { return _io->getWindowSize(); }

void Terminal::registerDefaultKeyListeners() {
    onKeyPressed(Key::Enter, [](const Key &, Line &, const Cursor &cursor, const Terminal &terminal) {
        cursor.moveToEnd();
        terminal.writeText("\n");
        return KeyPressedListener::Status::BREAK;
    });

    onKeyPressed(Key::Home, [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveToHome();
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::End, [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveToEnd();
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::Ctrl('a'), [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveToHome();
        return KeyPressedListener::Status::CONTINUE;
    });
    onKeyPressed(Key::Ctrl('e'), [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveToEnd();
        return KeyPressedListener::Status::CONTINUE;
    });
    onKeyPressed(Key::Ctrl('b'), [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveLeft();
        return KeyPressedListener::Status::CONTINUE;
    });
    onKeyPressed(Key::Ctrl('f'), [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveRight();
        return KeyPressedListener::Status::CONTINUE;
    });
    onKeyPressed(Key::Alt('b'), [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveWordLeft();
        return KeyPressedListener::Status::CONTINUE;
    });
    onKeyPressed(Key::Alt('f'), [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveWordRight();
        return KeyPressedListener::Status::CONTINUE;
    });
    onKeyPressed(Key::Ctrl('w'), [](const Key &, Line &line, const Cursor &cursor, Terminal &terminal) {
        terminal.killText(cursor, cursor.previousWordOffset(), line.cursorOffset(), true);
        return KeyPressedListener::Status::OK;
    });
    onKeyPressed(Key::Ctrl('u'), [](const Key &, Line &line, const Cursor &cursor, Terminal &terminal) {
        terminal.killText(cursor, 0, line.cursorOffset(), true);
        return KeyPressedListener::Status::OK;
    });
    onKeyPressed(Key::Ctrl('k'), [](const Key &, Line &line, const Cursor &cursor, Terminal &terminal) {
        terminal.killText(cursor, line.cursorOffset(), line.content().size(), false);
        return KeyPressedListener::Status::OK;
    });
    onKeyPressed(Key::Alt('d'), [](const Key &, Line &line, const Cursor &cursor, Terminal &terminal) {
        terminal.killText(cursor, line.cursorOffset(), cursor.nextWordOffset(), false);
        return KeyPressedListener::Status::OK;
    });
    onKeyPressed(Key::Ctrl('y'), [](const Key &, Line &, const Cursor &cursor, Terminal &terminal) {
        terminal.yankText(cursor);
        return KeyPressedListener::Status::OK;
    });
    onKeyPressed(Key::Ctrl('l'), [](const Key &, Line &line, const Cursor &, Terminal &terminal) {
        terminal.writeText("\033[2J\033[H");
        line.rebaseToCurrentRow();
        line.update();
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::ArrowLeft, [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveLeft();
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::ArrowRight, [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.moveRight();
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::ArrowUp, [](const Key &, Line &line, const Cursor &cursor, Terminal &terminal) {
        const auto history = terminal.history();
        if (!history->isManipulated()) history->setTopLine(line.content());
        const auto content = history->next();
        line.setContent(content);
        line.update();
        cursor.moveToEnd();
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::ArrowDown, [](const Key &, Line &line, const Cursor &cursor, Terminal &terminal) {
        if (terminal.history()->isManipulated()) {
            const auto content = terminal.history()->prev();
            line.setContent(content);
            line.update();
            cursor.moveToEnd();
        }
        return KeyPressedListener::Status::CONTINUE;
    });

    onKeyPressed(Key::Backspace, [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.eatChar();
        return KeyPressedListener::Status::OK;
    });

    onKeyPressed(Key::Delete, [](const Key &, Line &, const Cursor &cursor, Terminal &) {
        cursor.deleteChar();
        return KeyPressedListener::Status::OK;
    });

    addKeyPressedListener(Key::Tab, _completion);
}

void Terminal::registerDefaultLineEnteredListeners() {
    onLineEntered([](const std::string &content, Terminal &terminal) {
        if (content == "exit" || content == "quit") {
            terminal.writeText("bye!\n");
            return LineEnteredListener::Status::BREAK;
        }

        if (content == "history") {
            uint32_t i = 0;
            for (auto &line : terminal.history()->lines()) {
                if (i == 0) {
                    i++;
                    continue;
                }
                terminal.writeText(std::format("[{}] {}\n", i++, line));
            }
            return LineEnteredListener::Status::CONTINUE;
        }

        return LineEnteredListener::Status::OK;
    });

    _completion->insert({"exit", "history"});
}

KeyPressedListener::Status Terminal::handleKeyPressed(const Key &key, Line &line, Cursor &cursor) {
    if (_key_pressed_listeners.count(key)) {
        for (const auto &listener : _key_pressed_listeners[key]) {
            const auto status = listener->invoke(key, line, cursor, *this);
            if (status != KeyPressedListener::Status::OK) return status;
        }
    }

    if (_key_pressed_listeners.count(Key::Any)) {
        for (const auto &listener : _key_pressed_listeners[Key::Any]) {
            const auto status = listener->invoke(key, line, cursor, *this);
            if (status != KeyPressedListener::Status::OK) return status;
        }
    }

    return KeyPressedListener::Status::OK;
}

LineChangedListener::Status Terminal::handleLineChanged(const std::string &content, Line &line, Cursor &cursor) {
    for (const auto &listener : _line_changed_listeners) {
        const auto status = listener->invoke(content, line, cursor, *this);
        if (status != LineChangedListener::Status::OK) return status;
    }

    return LineChangedListener::Status::OK;
}

LineEnteredListener::Status Terminal::handleLineEntered(const std::string &content) {
    for (const auto &listener : _line_entered_listeners) {
        const auto status = listener->invoke(content, *this);
        if (status != LineEnteredListener::Status::OK) return status;
    }
    return LineEnteredListener::Status::OK;
}

} /* End of namespace skl::cmdly */

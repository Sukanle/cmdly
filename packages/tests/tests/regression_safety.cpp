/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import std.compat;

import skl.cmdly;
import mcpplibs.mtest;
import test_help;

using mcpplibs::mtest::eq;
using mcpplibs::mtest::expect;
using mcpplibs::mtest::fatal;
using mcpplibs::mtest::ne;
using mcpplibs::mtest::nothrow;
using mcpplibs::mtest::throws;
using mcpplibs::mtest::UTest;

namespace cmdly = skl::cmdly;

class PipedInputIO : public cmdly::IO {
public:
    explicit PipedInputIO(std::string input)
        : input_(std::move(input)) {}

    [[nodiscard]] bool isInteractive() const override { return false; }
    cmdly::Key getKey() override {
        if (position_ == input_.size()) return cmdly::Key::EndOfFile;
        return cmdly::Key(input_[position_++]);
    }
    char getChar() override { return -1; }
    void write(const std::string &text) const override { output_ += text; }
    void getWindowSize(std::size_t *cols, std::size_t *rows) const override {
        *cols = 80;
        *rows = 24;
    }
    [[nodiscard]] const std::string &output() const { return output_; }

private:
    std::string input_;
    std::size_t position_ = 0;
    mutable std::string output_;
};

UTest terminal_regression_piped_input_without_final_newline{"TerminalRegression: PipedInputWithoutFinalNewline", [] {
                                                                auto io = std::make_shared<PipedInputIO>("first\nlast");
                                                                cmdly::Terminal terminal(io);
                                                                terminal.setCursorStyle(cmdly::CursorStyle::Default);
                                                                expect(eq(terminal.readLine("prompt> "), "first"));
                                                                expect(!(terminal.endOfInput()));
                                                                expect(eq(terminal.readLine("prompt> "), "last"));
                                                                expect(terminal.endOfInput());
                                                                expect(eq(terminal.readLine("prompt> "), ""));
                                                                expect(io->output().empty());
                                                            }};

UTest terminal_regression_piped_run_stops_at_end_of_input{
    "TerminalRegression: PipedRunStopsAtEndOfInput", [] {
        auto io = std::make_shared<PipedInputIO>("test\n");
        cmdly::Terminal terminal(io);
        int commands = 0;
        terminal.onLineEntered([&commands](const std::string &content, cmdly::Terminal &) {
            if (content == "test") ++commands;
            return cmdly::LineEnteredListener::Status::OK;
        });
        terminal.run("prompt> ");
        expect(terminal.endOfInput());
        expect(eq(commands, 1));
        expect(io->output().empty());
    }};

UTest safety_regression_empty_special_key_sequence{"SafetyRegression: EmptySpecialKeySequence", [] {
                                                       const cmdly::Key key(std::string{});
                                                       expect(key.isSpecial());
                                                       expect(key.sequence().empty());
                                                   }};

UTest safety_regression_zero_capacity_history{"SafetyRegression: ZeroCapacityHistory", [] {
                                                  cmdly::MemoryHistory history(0);
                                                  history.insert("command");
                                                  expect(eq(history.length(), 0U));
                                              }};

UTest safety_regression_clear_resets_navigation{"SafetyRegression: ClearResetsNavigation", [] {
                                                    cmdly::MemoryHistory history;
                                                    history.insert("command");
                                                    history.setTopLine("draft");
                                                    expect(eq(history.next(), "command"));
                                                    history.clear();
                                                    expect(!(history.isManipulated()));
                                                    expect(eq(history.length(), 0U));
                                                    expect(eq(history.next(), ""));
                                                }};

UTest key_decoder_regression_consecutive_keys{"KeyDecoderRegression: ConsecutiveKeys", [] {
                                                  cmdly::KeyDecoder decoder;
                                                  decoder.feed('a');
                                                  decoder.feed('b');
                                                  expect(fatal(decoder.hasKey()));
                                                  expect(eq(decoder.nextKey(), cmdly::Key('a')));
                                                  expect(eq(decoder.nextKey(), cmdly::Key('b')));
                                                  expect(!(decoder.hasKey()));
                                              }};

UTest key_decoder_regression_end_of_file_is_not_ctrl_d{"KeyDecoderRegression: EndOfFileIsNotCtrlD", [] {
                                                           expect(ne(cmdly::Key::EndOfFile, cmdly::Key::Ctrl('d')));
                                                           expect(ne(cmdly::Key::EndOfFile, cmdly::Key::Esc));
                                                       }};

UTest key_decoder_regression_escape_timeout{"KeyDecoderRegression: EscapeTimeout", [] {
                                                cmdly::KeyDecoder decoder;
                                                decoder.feed(0x1b);
                                                expect(!(decoder.hasKey()));
                                                decoder.flush();
                                                expect(fatal(decoder.hasKey()));
                                                expect(eq(decoder.nextKey(), cmdly::Key::Esc));
                                            }};

UTest key_decoder_regression_consecutive_escapes{"KeyDecoderRegression: ConsecutiveEscapes", [] {
                                                     cmdly::KeyDecoder decoder;
                                                     decoder.feed(0x1b);
                                                     decoder.feed(0x1b);
                                                     expect(fatal(decoder.hasKey()));
                                                     expect(eq(decoder.nextKey(), cmdly::Key::Esc));
                                                     expect(!(decoder.hasKey()));

                                                     decoder.flush();
                                                     expect(fatal(decoder.hasKey()));
                                                     expect(eq(decoder.nextKey(), cmdly::Key::Esc));
                                                     expect(!(decoder.hasKey()));
                                                 }};

UTest key_decoder_regression_escape_followed_by_alt_key{"KeyDecoderRegression: EscapeFollowedByAltKey", [] {
                                                            cmdly::KeyDecoder decoder;
                                                            decoder.feed(0x1b);
                                                            decoder.feed(0x1b);
                                                            decoder.feed('x');

                                                            expect(fatal(decoder.hasKey()));
                                                            expect(eq(decoder.nextKey(), cmdly::Key::Esc));
                                                            expect(fatal(decoder.hasKey()));
                                                            expect(eq(decoder.nextKey(), cmdly::Key::Alt('x')));
                                                            expect(!(decoder.hasKey()));
                                                        }};

UTest key_decoder_regression_arrow_keys{"KeyDecoderRegression: ArrowKeys", [] {
                                            cmdly::KeyDecoder decoder;
                                            for (unsigned char byte : std::string("\x1b[A")) {
                                                decoder.feed(byte);
                                            }
                                            expect(eq(decoder.nextKey(), cmdly::Key::ArrowUp));

                                            for (unsigned char byte : std::string("\x1bOD")) {
                                                decoder.feed(byte);
                                            }
                                            expect(eq(decoder.nextKey(), cmdly::Key::ArrowLeft));
                                        }};

UTest key_decoder_regression_special_sequences{"KeyDecoderRegression: SpecialSequences", [] {
                                                   cmdly::KeyDecoder decoder;
                                                   for (unsigned char byte : std::string("\x1b[3~")) {
                                                       decoder.feed(byte);
                                                   }
                                                   expect(eq(decoder.nextKey(), cmdly::Key::Delete));

                                                   for (unsigned char byte : std::string("\x1b[1;5D")) {
                                                       decoder.feed(byte);
                                                   }
                                                   expect(eq(decoder.nextKey(), cmdly::Key("\x1b[1;5D")));

                                                   for (unsigned char byte : std::string("\x1b[24~")) {
                                                       decoder.feed(byte);
                                                   }
                                                   expect(eq(decoder.nextKey(), cmdly::Key::F12));
                                               }};

UTest key_decoder_regression_alt_and_incomplete_sequence{"KeyDecoderRegression: AltAndIncompleteSequence", [] {
                                                             cmdly::KeyDecoder decoder;
                                                             decoder.feed(0x1b);
                                                             decoder.feed('x');
                                                             expect(eq(decoder.nextKey(), cmdly::Key::Alt('x')));

                                                             decoder.feed(0x1b);
                                                             decoder.feed('[');
                                                             decoder.flush();
                                                             expect(eq(decoder.nextKey(), cmdly::Key("\x1b[")));
                                                             expect(!(decoder.hasKey()));
                                                         }};

UTest key_decoder_regression_repeated_escape{"KeyDecoderRegression: RepeatedEscape", [] {
                                                 cmdly::KeyDecoder decoder;
                                                 decoder.feed(0x1b);
                                                 decoder.feed(0x1b);
                                                 expect(eq(decoder.nextKey(), cmdly::Key::Esc));
                                                 decoder.flush();
                                                 expect(eq(decoder.nextKey(), cmdly::Key::Esc));
                                             }};

class LineRendererCaptureIO : public cmdly::IO {
public:
    mutable std::string output;
    std::size_t columns = 10;

    cmdly::Key getKey() override { return cmdly::Key::Enter; }

    char getChar() override { return -1; }

    void write(const std::string &value) const override { output += value; }

    void getWindowSize(std::size_t *cols, std::size_t *rows) const override {
        *cols = columns;
        *rows = 24;
    }
}; /* End of class LineRendererCaptureIO */

UTest line_renderer_regression_cursor_move_redraws_after_window_resize{
    "LineRendererRegression: CursorMoveRedrawsAfterWindowResize", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText("abcdefghijk");
        expect(eq(line.cursorRow(), 1U));

        io->columns = 20;
        io->output.clear();
        cursor.moveToHome();
        expect(eq(line.cursorRow(), 0U));
        expect(eq(line.cursorCol(), 4U));
        expect(ne(io->output.find("abcdefghijk"), std::string::npos));
    }};

UTest line_renderer_regression_unknown_window_width_does_not_recurse{
    "LineRendererRegression: UnknownWindowWidthDoesNotRecurse", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        io->columns = 0;
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText("abc");
        cursor.moveToHome();
        cursor.moveToEnd();
        expect(eq(line.content(), "abc"));
        expect(eq(line.cursorOffset(), 3U));
    }};

UTest utf8_regression_combining_mark_is_edited_as_one_cluster{
    "Utf8Regression: CombiningMarkIsEditedAsOneCluster", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText("e\xcc\x81x");   // e + combining acute accent + x
        expect(eq(cmdly::utf8::displayWidth(line.content(), line.content().size()), 2U));
        cursor.moveLeft();
        cursor.eatChar();
        expect(eq(line.content(), "x"));
    }};

UTest utf8_regression_joined_emoji_occupies_two_cells{
    "Utf8Regression: JoinedEmojiOccupiesTwoCells", [] {
        const std::string emoji = "👩‍💻";
        expect(eq(cmdly::utf8::displayWidth(emoji, emoji.size()), 2U));
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText(emoji + "x");
        cursor.moveLeft();
        cursor.eatChar();
        expect(eq(line.content(), "x"));
    }};

UTest line_renderer_regression_editing_wrapped_line_does_not_query_cursor_position{
    "LineRendererRegression: EditingWrappedLineDoesNotQueryCursorPosition", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        expect(eq(io->output.find("\033[6n"), std::string::npos));

        for (char c : std::string("abcdefghijk")) {
            cursor.putChar(c);
        }
        expect(eq(line.content(), "abcdefghijk"));
        expect(eq(line.cursorRow(), 1U));
        expect(eq(line.cursorCol(), 5U));

        cursor.moveToHome();
        expect(eq(line.cursorOffset(), 0U));
        cursor.moveRight();
        cursor.putChar('Z');
        expect(eq(line.content(), "aZbcdefghijk"));
        cursor.eatChar();
        expect(eq(line.content(), "abcdefghijk"));
        cursor.deleteChar();
        expect(eq(line.content(), "acdefghijk"));
        cursor.moveToEnd();
        expect(eq(line.cursorOffset(), line.content().size()));
        expect(eq(io->output.find("\033[6n"), std::string::npos));
        expect(ne(io->output.find("\r\n"), std::string::npos));
    }};

UTest utf8_regression_decoder_collects_multi_byte_characters{
    "Utf8Regression: DecoderCollectsMultiByteCharacters", [] {
        cmdly::KeyDecoder decoder;
        for (unsigned char byte : std::string("zażółć")) {
            decoder.feed(byte);
        }
        std::string result;
        while (decoder.hasKey()) {
            const auto key = decoder.nextKey();
            result += key.text().empty() ? std::string(1, key.code()) : key.text();
        }
        expect(eq(result, "zażółć"));
    }};

UTest utf8_regression_cursor_edits_complete_characters{
    "Utf8Regression: CursorEditsCompleteCharacters", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText("zażółć");
        expect(eq(line.cursorOffset(), std::string("zażółć").size()));
        cursor.moveLeft();
        cursor.eatChar();
        expect(eq(line.content(), "zażóć"));
        cursor.deleteChar();
        expect(eq(line.content(), "zażó"));
        cursor.moveToHome();
        cursor.moveRight();
        cursor.putText("界");
        expect(eq(line.content(), "z界ażó"));
        expect(eq(line.cursorCol(), 7U));
    }};

UTest utf8_regression_wrapped_renderer_uses_display_cells{
    "Utf8Regression: WrappedRendererUsesDisplayCells", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText("żółć界界");
        expect(eq(line.cursorRow(), 1U));
        expect(eq(line.cursorCol(), 3U));
        cursor.moveLeft();
        expect(eq(line.cursorCol(), 10U));
    }};

UTest utf8_regression_double_width_character_at_line_boundary{
    "Utf8Regression: DoubleWidthCharacterAtLineBoundary", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        cursor.putText("abcdef界");
        expect(eq(line.cursorRow(), 1U));
        expect(eq(line.cursorCol(), 3U));
        cursor.moveLeft();
        expect(eq(line.cursorRow(), 0U));
        expect(eq(line.cursorCol(), 10U));
    }};

class HistorySearchIO : public cmdly::IO {
public:
    explicit HistorySearchIO(std::deque<cmdly::Key> keys)
        : keys_(std::move(keys)) {}

    cmdly::Key getKey() override {
        const auto key = keys_.front();
        keys_.pop_front();
        return key;
    }

    char getChar() override { return 0; }

    void write(const std::string &data) const override { output_ += data; }

    void getWindowSize(std::size_t *cols, std::size_t *rows) const override {
        *cols = 80;
        *rows = 24;
    }

    [[nodiscard]] const std::string &output() const { return output_; }

private:
    std::deque<cmdly::Key> keys_;
    mutable std::string output_;
}; /* End of class HistorySearchIO */

UTest terminal_regression_enter_does_not_redraw_prompt_after_newline{
    "TerminalRegression: EnterDoesNotRedrawPromptAfterNewline", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{
            cmdly::Key('h'), cmdly::Key('e'), cmdly::Key('l'), cmdly::Key('p'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        terminal.history()->insert("help me");

        expect(eq(terminal.readLine("console> "), "help"));
        expect(fatal(!(io->output().empty())));
        expect(eq(io->output().back(), '\n'));
    }};

UTest highlighter_regression_python_tokens{
    "HighlighterRegression: PythonTokens", [] {
        const std::string input = "a = 1 b = \"123\" d::a = 0.12 maks() func(1, \"abc\", key=12, val=\"123\")";
        const auto spans = cmdly::highlighters::python(input);
        const auto hasSpan = [&](const std::string &token, const cmdly::TextStyle &style) {
            return std::any_of(spans.begin(), spans.end(), [&](const auto &span) {
                return input.substr(span.start, span.length) == token && span.style == style;
            });
        };
        expect(hasSpan("a", cmdly::TextStyle(cmdly::Color::Blue)));
        expect(hasSpan("d::a", cmdly::TextStyle(cmdly::Color::Blue)));
        expect(hasSpan("0.12", cmdly::TextStyle(cmdly::Color::Yellow)));
        expect(hasSpan("\"123\"", cmdly::TextStyle(cmdly::Color::Green)));
        expect(hasSpan("maks", cmdly::TextStyle(cmdly::Color::Magenta)));
        expect(hasSpan("func", cmdly::TextStyle(cmdly::Color::Magenta)));
        expect(hasSpan("key", cmdly::TextStyle(cmdly::Color::Blue)));
        expect(hasSpan("12", cmdly::TextStyle(cmdly::Color::Yellow)));
    }};

UTest highlighter_regression_incomplete_string_and_function{"HighlighterRegression: IncompleteStringAndFunction", [] {
                                                                const auto spans =
                                                                    cmdly::highlighters::python("func(\"unfinished");
                                                                expect(fatal(eq(spans.size(), 2U)));
                                                                expect(eq(spans[0].start, 0U));
                                                                expect(eq(spans[0].length, 4U));
                                                                expect(eq(spans[1].start, 5U));
                                                                expect(eq(spans[1].length, 11U));
                                                            }};

UTest emacs_keys_regression_move_by_character_and_word{
    "EmacsKeysRegression: MoveByCharacterAndWord", [] {
        auto io =
            std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('a'), cmdly::Key('b'), cmdly::Key(' '),
                cmdly::Key('c'), cmdly::Key('d'), cmdly::Key::Alt('b'), cmdly::Key::Ctrl('f'), cmdly::Key::Ctrl('b'),
                cmdly::Key::Alt('f'), cmdly::Key::Ctrl('a'), cmdly::Key::Ctrl('e'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        expect(eq(terminal.readLine("p> "), "ab cd"));
    }};

UTest emacs_keys_regression_consecutive_backward_kills_accumulate_for_yank{
    "EmacsKeysRegression: ConsecutiveBackwardKillsAccumulateForYank", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('o'), cmdly::Key('n'),
            cmdly::Key('e'), cmdly::Key(' '), cmdly::Key('t'), cmdly::Key('w'), cmdly::Key('o'), cmdly::Key::Ctrl('w'),
            cmdly::Key::Ctrl('w'), cmdly::Key::Ctrl('y'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        expect(eq(terminal.readLine("p> "), "one two"));
    }};

UTest emacs_keys_regression_forward_kill_and_yank{
    "EmacsKeysRegression: ForwardKillAndYank", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('a'), cmdly::Key('b'),
            cmdly::Key(' '), cmdly::Key('c'), cmdly::Key('d'), cmdly::Key::Ctrl('a'), cmdly::Key::Alt('d'),
            cmdly::Key::Ctrl('y'), cmdly::Key::Ctrl('e'), cmdly::Key::Ctrl('u'), cmdly::Key::Ctrl('y'),
            cmdly::Key::Ctrl('a'), cmdly::Key::Ctrl('k'), cmdly::Key::Ctrl('y'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        expect(eq(terminal.readLine("p> "), "ab cd"));
    }};

UTest emacs_keys_regression_ctrl_l_clears_and_redraws{
    "EmacsKeysRegression: CtrlLClearsAndRedraws", [] {
        auto io = std::make_shared<HistorySearchIO>(
            std::deque<cmdly::Key>{cmdly::Key('a'), cmdly::Key::Ctrl('l'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        expect(eq(terminal.readLine("p> "), "a"));
        expect(ne(io->output().find("\033[2J\033[H"), std::string::npos));
    }};

UTest terminal_regression_ctrl_c_cancels_line_without_saving_history{
    "TerminalRegression: CtrlCCancelsLineWithoutSavingHistory", [] {
        auto io = std::make_shared<HistorySearchIO>(
            std::deque<cmdly::Key>{cmdly::Key('a'), cmdly::Key::Ctrl('c'), cmdly::Key('b'), cmdly::Key::Enter});
        auto history = std::make_shared<cmdly::MemoryHistory>();
        cmdly::Terminal terminal(io, history);
        const auto canceled = terminal.readLineWithStatus("p> ");
        expect(eq(canceled.status, cmdly::Terminal::ReadLineStatus::Interrupted));
        expect(canceled.text.empty());
        expect(eq(history->length(), 0U));
        const auto accepted = terminal.readLineWithStatus("p> ");
        expect(eq(accepted.status, cmdly::Terminal::ReadLineStatus::Accepted));
        expect(eq(accepted.text, "b"));
    }};

UTest terminal_regression_ctrl_d_deletes_character_or_signals_e_o_f{
    "TerminalRegression: CtrlDDeletesCharacterOrSignalsEOF", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('a'), cmdly::Key('b'),
            cmdly::Key::ArrowLeft, cmdly::Key::Ctrl('d'), cmdly::Key::Enter, cmdly::Key::Ctrl('d')});
        cmdly::Terminal terminal(io);
        const auto accepted = terminal.readLineWithStatus("p> ");
        expect(eq(accepted.status, cmdly::Terminal::ReadLineStatus::Accepted));
        expect(eq(accepted.text, "a"));
        const auto eof = terminal.readLineWithStatus("p> ");
        expect(eq(eof.status, cmdly::Terminal::ReadLineStatus::EndOfFile));
        expect(terminal.endOfInput());
    }};

UTest terminal_regression_stream_e_o_f_is_not_an_exit_command{
    "TerminalRegression: StreamEOFIsNotAnExitCommand", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key::EndOfFile});
        cmdly::Terminal terminal(io);
        const auto result = terminal.readLineWithStatus("p> ");
        expect(eq(result.status, cmdly::Terminal::ReadLineStatus::EndOfFile));
        expect(result.text.empty());
        expect(eq(terminal.history()->length(), 0U));
    }};

UTest completion_regression_completes_command_at_cursor_without_dropping_arguments{
    "CompletionRegression: CompletesCommandAtCursorWithoutDroppingArguments", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{
            cmdly::Key('s'), cmdly::Key('t'), cmdly::Key::ArrowLeft, cmdly::Key::Tab, cmdly::Key::Enter});
        auto completion = std::make_shared<cmdly::Completion>();
        completion->insert("status");
        cmdly::Terminal terminal(io, std::make_shared<cmdly::MemoryHistory>(), completion);
        expect(eq(terminal.readLine("p> "), "status "));
    }};

UTest completion_regression_keeps_arguments_after_completed_token{
    "CompletionRegression: KeepsArgumentsAfterCompletedToken", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        line.setContent("st --fast");
        line.setCursorOffset(1, false);
        cmdly::Terminal terminal(io);
        cmdly::Completion completion;
        completion.insert("status");

        completion.invoke(cmdly::Key::Tab, line, cursor, terminal);
        expect(eq(line.content(), "status --fast"));
        expect(eq(line.cursorOffset(), 6U));
    }};

UTest completion_regression_does_not_suggest_command_names_as_arguments{
    "CompletionRegression: DoesNotSuggestCommandNamesAsArguments", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('e'), cmdly::Key('x'),
            cmdly::Key('i'), cmdly::Key('t'), cmdly::Key(' '), cmdly::Key::Tab, cmdly::Key::Tab, cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        expect(eq(terminal.readLine("p> "), "exit "));
        expect(eq(io->output().find("exit     history"), std::string::npos));
    }};

UTest completion_regression_argument_handler_completes_token_and_preserves_suffix{
    "CompletionRegression: ArgumentHandlerCompletesTokenAndPreservesSuffix", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        line.setContent("node restart rx --force");
        line.setCursorOffset(15, false);   // After rx, before the next argument.
        cmdly::Terminal terminal(io);
        cmdly::Completion completion;
        bool called = false;
        completion.setArgumentHandler([&called](const cmdly::Completion::Context &ctx) {
            called = true;
            expect(eq(ctx.line, "node restart rx --force"));
            expect(eq(ctx.prefix, "rx"));
            expect(eq(ctx.token_start, 13U));
            expect(eq(ctx.token_end, 15U));
            return std::vector<std::string>{"rx_01", "tx_01"};
        });

        completion.invoke(cmdly::Key::Tab, line, cursor, terminal);
        expect(called);
        expect(eq(line.content(), "node restart rx_01 --force"));
        expect(eq(line.cursorOffset(), 18U));
    }};

UTest completion_regression_argument_handler_is_not_called_for_command_name{
    "CompletionRegression: ArgumentHandlerIsNotCalledForCommandName", [] {
        auto io = std::make_shared<LineRendererCaptureIO>();
        cmdly::Line line("p> ", cmdly::TextStyle::Default, cmdly::TextStyle::Default, io);
        cmdly::Cursor cursor(line, io);
        line.setContent("sta");
        line.setCursorOffset(3, false);
        cmdly::Terminal terminal(io);
        cmdly::Completion completion;
        completion.insert("status");
        completion.setArgumentHandler([](const cmdly::Completion::Context &) -> std::vector<std::string> {
            throw std::logic_error("argument handler called for command name");
        });

        expect(nothrow([&] { completion.invoke(cmdly::Key::Tab, line, cursor, terminal); }));
        expect(eq(line.content(), "status "));
    }};

UTest autosuggestion_regression_right_arrow_accepts_history_suffix{
    "AutosuggestionRegression: RightArrowAcceptsHistorySuffix", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("node restart rx_01");
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('n'), cmdly::Key('o'),
            cmdly::Key('d'), cmdly::Key('e'), cmdly::Key::ArrowRight, cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("p> "), "node restart rx_01"));
        expect(ne(io->output().find("\033[2m restart rx_01"), std::string::npos));
    }};

UTest autosuggestion_regression_enter_does_not_accept_history_suffix{
    "AutosuggestionRegression: EnterDoesNotAcceptHistorySuffix", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("node restart rx_01");
        auto io = std::make_shared<HistorySearchIO>(
            std::deque<cmdly::Key>{cmdly::Key('n'), cmdly::Key('o'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("p> "), "no"));
    }};

UTest autosuggestion_regression_end_accepts_suggestion_and_can_be_disabled{
    "AutosuggestionRegression: EndAcceptsSuggestionAndCanBeDisabled", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("history");
        auto io = std::make_shared<HistorySearchIO>(
            std::deque<cmdly::Key>{cmdly::Key('h'), cmdly::Key::End, cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("p> "), "history"));

        auto disabled_io = std::make_shared<HistorySearchIO>(
            std::deque<cmdly::Key>{cmdly::Key('h'), cmdly::Key::End, cmdly::Key::Enter});
        cmdly::Terminal disabled(disabled_io, history);
        disabled.setAutosuggestionsEnabled(false);
        expect(eq(disabled.readLine("p> "), "h"));
        expect(eq(disabled_io->output().find("\033[2m"), std::string::npos));
    }};

UTest completion_regression_non_tab_key_resets_empty_line_tab_counter{
    "CompletionRegression: NonTabKeyResetsEmptyLineTabCounter", [] {
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{
            cmdly::Key::Tab, cmdly::Key('x'), cmdly::Key::Backspace, cmdly::Key::Tab, cmdly::Key::Enter});
        cmdly::Terminal terminal(io);
        expect(eq(terminal.readLine("p> "), ""));
        const auto &output = io->output();
        expect(eq(std::count(output.begin(), output.end(), '\a'), 2));
    }};

UTest history_search_regression_find_matches_from_newest{"HistorySearchRegression: FindMatchesFromNewest", [] {
                                                             cmdly::MemoryHistory history;
                                                             history.insert("git status");
                                                             history.insert("make build");
                                                             history.insert("git push");

                                                             expect(eq(history.find("git"), 0U));
                                                             expect(eq(history.find("git", 1), 2U));
                                                             expect(eq(history.find("missing"), history.length()));
                                                         }};

UTest history_search_regression_accept_most_recent_match{
    "HistorySearchRegression: AcceptMostRecentMatch", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("git status");
        history->insert("make build");
        history->insert("git push");
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{
            cmdly::Key::Ctrl('r'), cmdly::Key('g'), cmdly::Key('i'), cmdly::Key('t'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("console> "), "git push"));
        expect(ne(io->output().find("(reverse-i-search)`git': "), std::string::npos));
        // The highlighter inserts ANSI style codes between rendered tokens.
        const auto visible_output = std::regex_replace(io->output(), std::regex("\033\\[[0-9;]*[A-Za-z]"), "");
        expect(ne(visible_output.find("git push"), std::string::npos));
    }};

UTest history_search_regression_repeat_search_selects_older_match{
    "HistorySearchRegression: RepeatSearchSelectsOlderMatch", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("git status");
        history->insert("make build");
        history->insert("git push");
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key::Ctrl('r'), cmdly::Key('g'),
            cmdly::Key('i'), cmdly::Key('t'), cmdly::Key::Ctrl('r'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("console> "), "git status"));
    }};

UTest history_search_regression_cancel_restores_draft{
    "HistorySearchRegression: CancelRestoresDraft", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("git push");
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key('d'), cmdly::Key('r'),
            cmdly::Key::Ctrl('r'), cmdly::Key('g'), cmdly::Key::Esc, cmdly::Key('a'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("console> "), "dra"));
    }};

UTest history_search_regression_backspace_and_utf8_query{
    "HistorySearchRegression: BackspaceAndUtf8Query", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("zażółć");
        auto io = std::make_shared<HistorySearchIO>(std::deque<cmdly::Key>{cmdly::Key::Ctrl('r'), cmdly::Key::Text("ż"),
            cmdly::Key::Backspace, cmdly::Key::Text("ó"), cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("console> "), "zażółć"));
    }};

UTest history_search_regression_missing_match_keeps_draft{
    "HistorySearchRegression: MissingMatchKeepsDraft", [] {
        auto history = std::make_shared<cmdly::MemoryHistory>();
        history->insert("git push");
        auto io = std::make_shared<HistorySearchIO>(
            std::deque<cmdly::Key>{cmdly::Key('x'), cmdly::Key::Ctrl('r'), cmdly::Key('z'), cmdly::Key::Enter});
        cmdly::Terminal terminal(io, history);
        expect(eq(terminal.readLine("console> "), "x"));
        expect(ne(io->output().find("failed reverse-i-search"), std::string::npos));
    }};

UTest key_decoder_regression_bracketed_paste_multiline_is_single_event{
    "KeyDecoderRegression: BracketedPasteMultilineIsSingleEvent", [] {
        cmdly::KeyDecoder decoder;
        for (unsigned char byte : std::string("\x1b[200~first\r\nsecond\t\x1b[31m\x1b[201~")) {
            decoder.feed(byte);
        }
        expect(fatal(decoder.hasKey()));
        const auto key = decoder.nextKey();
        expect(key.isPaste());
        expect(eq(key.text(), "first  second [31m"));
        expect(!(decoder.hasKey()));
    }};

UTest key_decoder_regression_bracketed_paste_split_end_marker{
    "KeyDecoderRegression: BracketedPasteSplitEndMarker", [] {
        cmdly::KeyDecoder decoder;
        for (unsigned char byte : std::string("\x1b[200~abc\x1b[20")) {
            decoder.feed(byte);
        }
        expect(decoder.pasting());
        expect(!(decoder.hasKey()));
        for (unsigned char byte : std::string("1~z")) {
            decoder.feed(byte);
        }
        expect(fatal(decoder.hasKey()));
        expect(eq(decoder.nextKey().text(), "abc"));
        expect(eq(decoder.nextKey(), cmdly::Key('z')));
    }};

UTest key_decoder_regression_incomplete_paste_is_discarded{
    "KeyDecoderRegression: IncompletePasteIsDiscarded", [] {
        cmdly::KeyDecoder decoder;
        for (unsigned char byte : std::string("\x1b[200~hello\n")) {
            decoder.feed(byte);
        }
        decoder.flush();
        expect(fatal(decoder.hasKey()));
        expect(decoder.nextKey().isPaste());
        expect(!(decoder.pasting()));
    }};

UTest key_decoder_regression_paste_at_limit_is_accepted{
    "KeyDecoderRegression: PasteAtLimitIsAccepted", [] {
        cmdly::KeyDecoder decoder(3);
        for (unsigned char byte : std::string("\x1b[200~abc\x1b[201~")) {
            decoder.feed(byte);
        }
        expect(fatal(decoder.hasKey()));
        const auto key = decoder.nextKey();
        expect(key.isPaste());
        expect(eq(key.text(), "abc"));
    }};

UTest key_decoder_regression_oversized_paste_is_discarded_without_leaking_keys{
    "KeyDecoderRegression: OversizedPasteIsDiscardedWithoutLeakingKeys", [] {
        cmdly::KeyDecoder decoder(3);
        for (unsigned char byte : std::string("\x1b[200~abcd\n\x1b[201~z")) {
            decoder.feed(byte);
        }
        expect(fatal(decoder.hasKey()));
        const auto paste = decoder.nextKey();
        expect(paste.isPaste());
        expect(paste.text().empty());
        expect(fatal(decoder.hasKey()));
        expect(eq(decoder.nextKey(), cmdly::Key('z')));
        expect(!(decoder.hasKey()));
    }};

UTest key_decoder_regression_paste_limit_works_after_reset{
    "KeyDecoderRegression: PasteLimitWorksAfterReset", [] {
        cmdly::KeyDecoder decoder(0);
        for (unsigned char byte : std::string("\x1b[200~x\x1b[201~")) {
            decoder.feed(byte);
        }
        expect(decoder.nextKey().text().empty());
        decoder.reset();
        for (unsigned char byte : std::string("\x1b[200~y\x1b[201~")) {
            decoder.feed(byte);
        }
        expect(decoder.nextKey().text().empty());
    }};

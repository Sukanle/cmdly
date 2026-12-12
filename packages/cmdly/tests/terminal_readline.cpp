/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import std.compat;

import skl.cmdly;
import mcpplibs.mtest;

import test_help;

using mcpplibs::mtest::eq;
using mcpplibs::mtest::expect;
using mcpplibs::mtest::throws;
using mcpplibs::mtest::UTest;

UTest read_line{"readLine returns the typed command", [] {
                    auto io = std::make_shared<RecordingIO>();
                    io->keys = {skl::cmdly::Key('a'), skl::cmdly::Key('b'), skl::cmdly::Key('c'), skl::cmdly::Key::Enter};
                    io->chars = cursor_reply();
                    skl::cmdly::Terminal terminal(io);

                    auto line = terminal.readLine("prompt> ");

                    expect(eq(line, "abc"));
                    expect(!io->writes.empty());
                }};

UTest read_line_without_cursor_reply{"readLine falls back when the cursor position is unavailable", [] {
                                         auto io = std::make_shared<RecordingIO>();
                                         io->keys = {skl::cmdly::Key('o'), skl::cmdly::Key('k'), skl::cmdly::Key::Enter};
                                         skl::cmdly::Terminal terminal(io);

                                         auto line = terminal.readLine("prompt> ");

                                         expect(eq(line, "ok"));
                                         expect(!io->writes.empty());
                                     }};

UTest read_line_backspace{"backspace edits the current line", [] {
                              auto io = std::make_shared<RecordingIO>();
                              io->keys = {skl::cmdly::Key('a'), skl::cmdly::Key('b'), skl::cmdly::Key::Backspace,
                                  skl::cmdly::Key('c'), skl::cmdly::Key::Enter};
                              io->chars = cursor_reply();
                              skl::cmdly::Terminal terminal(io);

                              auto line = terminal.readLine("prompt> ");

                              expect(eq(line, "ac"));
                          }};

UTest read_line_history{"arrow up recalls the previous line", [] {
                            auto io = std::make_shared<RecordingIO>();
                            io->keys = {skl::cmdly::Key('o'), skl::cmdly::Key('n'), skl::cmdly::Key('e'), skl::cmdly::Key::Enter,
                                skl::cmdly::Key::ArrowUp, skl::cmdly::Key::Enter};
                            io->chars = cursor_reply();
                            skl::cmdly::Terminal terminal(io);

                            expect(eq(terminal.readLine("prompt> "), "one"));
                            expect(eq(terminal.readLine("prompt> "), "one"));
                        }};

UTest invalid_cursor_reply{"an invalid cursor reply is a CursorError", [] {
                               auto io = std::make_shared<RecordingIO>();
                               io->keys = {skl::cmdly::Key::Enter};
                               io->chars = {'\033', '[', '0', ';', '0', 'R'};
                               skl::cmdly::Terminal terminal(io);

                               expect(throws<skl::cmdly::CursorError>([&] { (void)terminal.readLine("prompt> "); }));
                           }};

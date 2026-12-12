/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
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
using mcpplibs::mtest::UTest;

using namespace skl::cmdly;

UTest read_line{"readLine returns the typed command", [] {
                    auto io = std::make_shared<RecordingIO>();
                    io->keys = {Key('a'), Key('b'), Key('c'), Key::Enter};
                    Terminal terminal(io);

                    auto line = terminal.readLine("prompt> ").value();

                    expect(eq(line, "abc"));
                    expect(!io->writes.empty());
                }};

UTest read_line_backspace{"backspace edits the current line", [] {
                              auto io = std::make_shared<RecordingIO>();
                              io->keys = {Key('a'), Key('b'), Key::Backspace, Key('c'), Key::Enter};
                              Terminal terminal(io);

                              auto line = terminal.readLine("prompt> ").value();

                              expect(eq(line, "ac"));
                          }};

UTest read_line_history{"arrow up recalls the previous line", [] {
                            auto io = std::make_shared<RecordingIO>();
                            io->keys = {Key('o'), Key('n'), Key('e'), Key::Enter, Key::ArrowUp, Key::Enter};
                            Terminal terminal(io);

                            expect(eq(terminal.readLine("prompt> ").value(), "one"));
                            expect(eq(terminal.readLine("prompt> ").value(), "one"));
                        }};

UTest read_line_non_interactive{"a non-interactive stream returns lines without editing", [] {
                                    auto io = piped_io("first\nsecond\n");
                                    Terminal terminal(io);

                                    expect(eq(terminal.readLine("prompt> ").value(), "first"));
                                    expect(eq(terminal.readLine("prompt> ").value(), "second"));
                                    expect(io->output().empty());
                                }};

UTest read_line_end_of_input{"end of input is reported once", [] {
                                 auto io = piped_io("last");
                                 Terminal terminal(io);

                                 expect(eq(terminal.readLine("prompt> ").value(), "last"));
                                 expect(terminal.endOfInput());
                                 expect(eq(terminal.readLine("prompt> ").value(), ""));
                             }};

UTest read_line_reports_errors{"readLine reports IO errors instead of throwing", [] {
                                   auto io = std::make_shared<RecordingIO>();
                                   io->fail_writes = true;
                                   Terminal terminal(io);
                                   io->keys = {Key('a'), Key::Enter};

                                   const auto line = terminal.readLine("prompt> ");

                                   expect(!line);
                                   expect(eq(std::string(line.error().what()), "write failed"));
                               }};

UTest run_reports_errors{"run reports IO errors instead of throwing", [] {
                             auto io = std::make_shared<RecordingIO>();
                             io->fail_writes = true;
                             Terminal terminal(io);

                             const auto result = terminal.run("prompt> ");

                             expect(!result);
                             expect(eq(std::string(result.error().what()), "write failed"));
                         }};

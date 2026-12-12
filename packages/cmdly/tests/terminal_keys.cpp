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
using mcpplibs::mtest::UTest;

UTest scroll_cursor{"scroll keys move across the current line", [] {
                        auto io = std::make_shared<RecordingIO>();
                        io->keys = {skl::cmdly::Key('a'), skl::cmdly::Key::ArrowLeft, skl::cmdly::Key('x'), skl::cmdly::Key::Enter};
                        io->chars = cursor_reply();
                        skl::cmdly::Terminal terminal(io);

                        auto line = terminal.readLine("prompt> ");

                        expect(eq(line, "xa"));
                    }};

UTest completion_single{"tab completes a unique word", [] {
                            auto io = std::make_shared<RecordingIO>();
                            io->keys = {skl::cmdly::Key('h'), skl::cmdly::Key('e'), skl::cmdly::Key::Tab, skl::cmdly::Key::Enter};
                            io->chars = cursor_reply();
                            auto completion = std::make_shared<skl::cmdly::Completion>();
                            completion->insert("help");
                            skl::cmdly::Terminal terminal(io, std::make_shared<skl::cmdly::MemoryHistory>(), completion);

                            auto line = terminal.readLine("prompt> ");

                            expect(eq(line, "help "));
                        }};

UTest search_completion{"search finds words with a common prefix", [] {
                            skl::cmdly::Completion completion;
                            completion.insert({"help", "hello", "exit"});

                            auto result = completion.search("hel");

                            expect(eq(result->size(), 2u));
                            expect(eq(result->longest_common_prefix, "hel"));
                        }};

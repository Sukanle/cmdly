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

UTest scroll_cursor{
    "scroll keys move across the current line", [] {
        auto io = std::make_shared<RecordingIO>();
        io->keys = {skl::cmdly::Key('a'), skl::cmdly::Key::ArrowLeft, skl::cmdly::Key('x'), skl::cmdly::Key::Enter};
        skl::cmdly::Terminal terminal(io);

        auto line = terminal.readLine("prompt> ").value();

        expect(eq(line, "xa"));
    }};

UTest completion_single{
    "tab completes a unique word", [] {
        auto io = std::make_shared<RecordingIO>();
        io->keys = {skl::cmdly::Key('h'), skl::cmdly::Key('e'), skl::cmdly::Key::Tab, skl::cmdly::Key::Enter};
        auto completion = std::make_shared<skl::cmdly::Completion>();
        completion->insert("help");
        skl::cmdly::Terminal terminal(io, std::make_shared<skl::cmdly::MemoryHistory>(), completion);

        auto line = terminal.readLine("prompt> ").value();

        expect(eq(line, "help "));
    }};

UTest search_completion{"search finds words with a common prefix", [] {
                            skl::cmdly::Completion completion;
                            completion.insert({"help", "hello", "exit"});

                            auto result = completion.search("hel");

                            expect(eq(result->size(), 2u));
                            expect(eq(result->longest_common_prefix, "hel"));
                        }};

UTest decoder_named_keys{"terminal sequences decode to the named keys", [] {
                             skl::cmdly::KeyDecoder decoder;
                             const auto decode = [&decoder](const std::string &sequence) {
                                 for (const unsigned char byte : sequence)
                                     decoder.feed(byte);
                                 return decoder.nextKey().value();
                             };

                             expect(eq(decode("\x1b[2~"), skl::cmdly::Key::Insert));
                             expect(eq(decode("\x1b[29~"), skl::cmdly::Key::Menu));
                             expect(eq(decode("\x1b[7~"), skl::cmdly::Key::Home));
                             expect(eq(decode("\x1b[1~"), skl::cmdly::Key::Home));
                             expect(eq(decode("\x1b[8~"), skl::cmdly::Key::End));
                             expect(eq(decode("\x1b[4~"), skl::cmdly::Key::End));
                             expect(eq(decode("\x1bOP"), skl::cmdly::Key::F1));
                             expect(eq(decode("\x1b[24~"), skl::cmdly::Key::F12));
                         }};

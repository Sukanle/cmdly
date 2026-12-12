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

UTest plain_text{"writeText writes unstyled text verbatim", [] {
                     auto io = std::make_shared<RecordingIO>();
                     skl::cmdly::Terminal terminal(io);

                     terminal.writeText("some text");

                     expect(eq(io->writes.size(), 1u));
                     expect(eq(io->writes.front(), "some text"));
                 }};

UTest code_sequence{"writeText writes a key sequence", [] {
                        auto io = std::make_shared<RecordingIO>();
                        skl::cmdly::Terminal terminal(io);

                        terminal.writeText(skl::cmdly::Key::ArrowRight.str());

                        expect(eq(io->writes.size(), 1u));
                        expect(eq(io->writes.front(), "\033[C"));
                    }};

UTest styled_text{"writeText wraps styled text in escape sequences", [] {
                      auto io = std::make_shared<RecordingIO>();
                      skl::cmdly::Terminal terminal(io);

                      terminal.writeText("some text", skl::cmdly::TextStyle(skl::cmdly::Color::Red));

                      expect(eq(io->writes.size(), 3u));
                      expect(eq(io->writes[0], "\033[38;5;1m"));
                      expect(eq(io->writes[1], "some text"));
                      expect(eq(io->writes[2], "\033[m"));
                  }};

UTest size{"getSize asks the IO for the window size", [] {
               auto io = std::make_shared<RecordingIO>();
               io->cols = 80;
               io->rows = 25;
               skl::cmdly::Terminal terminal(io);

               auto size = terminal.getSize();

               expect(eq(size.cols, 80u));
               expect(eq(size.rows, 25u));
           }};

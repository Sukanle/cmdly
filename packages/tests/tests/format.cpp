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
using mcpplibs::mtest::UTest;

using namespace skl::cmdly;

UTest io_print_formats{"IO::print writes the formatted message", [] {
                           auto io = std::make_shared<RecordingIO>();

                           io->print("{} + {} = {}", 1, 2, 3);

                           expect(fatal(eq(io->writes.size(), 1u)));
                           expect(eq(io->writes.front(), "1 + 2 = 3"));
                       }};

UTest io_print_accepts_formatters{"IO::print writes types that have a std formatter", [] {
                                      auto io = std::make_shared<RecordingIO>();

                                      io->print("{}", Key::Enter);
                                      io->print("{}", TextStyle(Color::Red));

                                      expect(fatal(eq(io->writes.size(), 2u)));
                                      expect(eq(io->writes[0], Key::Enter.str()));
                                      expect(eq(io->writes[1], TextStyle(Color::Red).str()));
                                  }};

UTest std_formatters_match_str{
    "the std formatters render the same text as str()", [] {
        expect(eq(std::format("{}", Key::ArrowLeft), Key::ArrowLeft.str()));
        expect(eq(std::format("{}", TextStyle(Color::Blue)), TextStyle(Color::Blue).str()));
        expect(eq(std::format("{}", CursorStyle(RgbColor::Red)), CursorStyle(RgbColor::Red).str()));
    }};

UTest key_info{"Key::info describes plain and special keys", [] {
                   expect(eq(Key('a').info(), "<Key code=\"a\">"));
                   expect(eq(Key::Backspace.info(), "<Key code=\"\\127\">"));
                   expect(eq(Key::ArrowRight.info(), "<Key sequence=\"^[C\">"));
               }};

UTest std_format_specs{
    "the std formatter keeps format specifications", [] { expect(eq(std::format("{:>4}", Key::Text("ab")), "  ab")); }};

UTest style_sequences{"the style code sequences keep their exact bytes", [] {
                          expect(eq(TextStyle(Color::Red).str(), "\033[38;5;1m"));
                          expect(eq(TextStyle(Color::Default, Color::Default, FontStyle::BOLD).str(), "\033[1m"));
                          expect(eq(CursorStyle(RgbColor::Red).str(), "\033]12;#cd0000\033\\"));
                      }};

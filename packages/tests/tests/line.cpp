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

UTest empty_line{"a newly created line has length zero", [] {
                     skl::cmdly::Line line;
                     expect(eq(line.length(), 0u));
                     expect(eq(line.str(), ""));
                 }};

UTest append_line{"append adds characters and strings", [] {
                      skl::cmdly::Line line;
                      line.append('a');
                      expect(eq(line.str(), "a"));
                      expect(eq(line.length(), 1u));
                      line.append("abc");
                      expect(eq(line.length(), 4u));
                      expect(eq(line.str(), "aabc"));
                  }};

UTest insert_line{"insert places characters at an index", [] {
                      skl::cmdly::Line line;
                      line.append("simple");
                      expect(eq(line.length(), 6u));
                      line.insert(0, '$');
                      expect(eq(line.length(), 7u));
                      expect(eq(line.str(), "$simple"));
                      line.insert(4, '$');
                      expect(eq(line.length(), 8u));
                      expect(eq(line.str(), "$sim$ple"));
                      line.insert(8, '$');
                      expect(eq(line.length(), 9u));
                      expect(eq(line.str(), "$sim$ple$"));
                  }};

UTest remove_line{"remove deletes characters at an index", [] {
                      skl::cmdly::Line line;
                      line.append("simple");
                      expect(eq(line.length(), 6u));
                      line.remove(0);
                      expect(eq(line.length(), 5u));
                      expect(eq(line.str(), "imple"));
                      line.remove(4);
                      expect(eq(line.length(), 4u));
                      expect(eq(line.str(), "impl"));
                  }};

UTest content_line{"content excludes the prompt", [] {
                       auto io = std::make_shared<RecordingIO>();
                       skl::cmdly::Line line(
                           "prompt> ", skl::cmdly::TextStyle::Default, skl::cmdly::TextStyle::Default, io);

                       line.setContent("abc");

                       expect(eq(line.prompt(), "prompt> "));
                       expect(eq(line.content(), "abc"));
                   }};

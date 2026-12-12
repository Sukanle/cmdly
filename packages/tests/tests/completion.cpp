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

using mcpplibs::mtest::contains;
using mcpplibs::mtest::eq;
using mcpplibs::mtest::expect;
using mcpplibs::mtest::UTest;

using namespace skl::cmdly;

UTest completion_listing_pads_columns{"the second Tab lists candidates in aligned columns", [] {
                                          auto io = std::make_shared<RecordingIO>();
                                          auto completion = std::make_shared<Completion>();
                                          completion->insert({"status", "start"});
                                          Terminal terminal(io, std::make_shared<MemoryHistory>(), completion);

                                          io->keys = {Key('s'), Key('t'), Key::Tab, Key::Enter};
                                          const auto line = terminal.readLine("p> ").value();

                                          // The common prefix "sta" replaces the typed "st".
                                          expect(eq(line, "sta"));
                                          // Words are sorted; the longest one, "status", sets the
                                          // column width to 6 + 2.
                                          expect(contains(io->output(), "\nstart   status  \n"));
                                      }};

UTest completion_listing_wraps_at_window_width{
    "the listing wraps when the columns are exhausted", [] {
        auto io = std::make_shared<RecordingIO>();
        io->cols = 16;
        auto completion = std::make_shared<Completion>();
        completion->insert({"alpha", "alpine", "altitude"});
        Terminal terminal(io, std::make_shared<MemoryHistory>(), completion);

        io->keys = {Key('a'), Key('l'), Key::Tab, Key::Enter};
        (void)terminal.readLine("p> ").value();

        // "altitude" is 8 characters wide plus two columns
        // of alignment, so only one word fits in a 16 column
        // line.
        expect(contains(io->output(), "\nalpha     \nalpine    \naltitude  \n"));
    }};

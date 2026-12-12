/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

#include <cstdlib>

import std.compat;

import skl.cmdly;
import mcpplibs.mtest;

using mcpplibs::mtest::eq;
using mcpplibs::mtest::expect;
using mcpplibs::mtest::fatal;
using mcpplibs::mtest::nothrow;
using mcpplibs::mtest::throws;
using mcpplibs::mtest::UTest;

UTest empty_history{"a new history is empty", [] {
                        skl::cmdly::MemoryHistory history;
                        expect(eq(history.length(), 0u));
                    }};

UTest insert_history{"insert stores a line", [] {
                         skl::cmdly::MemoryHistory history;
                         history.insert("test");
                         expect(eq(history.length(), 1u));
                         expect(eq(history.next(), "test"));
                     }};

UTest walk_history{"next and prev walk the stored lines", [] {
                       skl::cmdly::MemoryHistory history;
                       history.insert("test1");
                       history.insert("test2");
                       history.insert("test3");
                       expect(eq(history.length(), 3u));
                       expect(eq(history.next(), "test3"));
                       expect(eq(history.next(), "test2"));
                       expect(eq(history.next(), "test1"));
                       expect(eq(history.next(), "test1"));
                       expect(eq(history.prev(), "test2"));
                       expect(eq(history.prev(), "test3"));
                       expect(eq(history.prev(), ""));
                   }};

UTest rewind_history{"rewind starts at the newest line again", [] {
                         skl::cmdly::MemoryHistory history;
                         history.insert("test1");
                         history.insert("test2");
                         history.insert("test3");
                         expect(eq(history.length(), 3u));
                         expect(eq(history.next(), "test3"));
                         expect(eq(history.next(), "test2"));
                         expect(eq(history.next(), "test1"));
                         history.rewind();
                         expect(eq(history.next(), "test3"));
                         expect(eq(history.next(), "test2"));
                         expect(eq(history.next(), "test1"));
                     }};

UTest duplicate_history{"insert moves a repeated line to the front", [] {
                            skl::cmdly::MemoryHistory history;
                            history.insert("one");
                            history.insert("two");
                            history.insert("one");
                            expect(eq(history.length(), 2u));
                            expect(eq(history.next(), "one"));
                            expect(eq(history.next(), "two"));
                        }};

UTest file_history_round_trip{"FileHistory saves and loads lines", [] {
                                  auto path =
                                      (std::filesystem::temp_directory_path() / "cmdly-history-XXXXXX").string();
                                  expect(fatal(::mkdtemp(path.data()) != nullptr));
                                  const auto file = std::filesystem::path(path) / "history";

                                  skl::cmdly::FileHistory history(file);
                                  expect(nothrow([&] { history.load(); }));
                                  history.insert("first");
                                  history.insert("second");
                                  history.save();

                                  skl::cmdly::FileHistory loaded(file);
                                  loaded.load();
                                  expect(fatal(eq(loaded.length(), 2u)));
                                  expect(eq(loaded.next(), "second"));
                                  expect(eq(loaded.next(), "first"));
                                  std::filesystem::remove_all(path);
                              }};

UTest file_history_save_failure_keeps_data{
    "a failed save does not replace the existing file", [] {
        auto path = (std::filesystem::temp_directory_path() / "cmdly-history-XXXXXX").string();
        expect(fatal(::mkdtemp(path.data()) != nullptr));
        const auto file = std::filesystem::path(path) / "history";
        {
            std::ofstream out(file);
            out << "preserved\n";
        }

        skl::cmdly::FileHistory history(std::filesystem::path(path) / "missing" / "history");
        history.insert("new command");
        expect(throws<skl::cmdly::IOError>([&] { history.save(); }));

        std::ifstream in(file);
        std::string line;
        expect(fatal(static_cast<bool>(std::getline(in, line))));
        expect(eq(line, "preserved"));
        std::filesystem::remove_all(path);
    }};

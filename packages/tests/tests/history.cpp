/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import std.compat;

import skl.cmdly;
import mcpplibs.mtest;

using mcpplibs::mtest::eq;
using mcpplibs::mtest::expect;
using mcpplibs::mtest::fatal;
using mcpplibs::mtest::UTest;

namespace {

// A fresh directory under the system temp directory. mkdtemp is POSIX-only,
// so the tests create the name themselves and let create_directory fail when
// another process took it.
std::filesystem::path make_temp_directory() {
    std::error_code error;
    const auto base = std::filesystem::temp_directory_path(error);
    if (error) return {};

    for (unsigned attempt = 0; attempt < 32; ++attempt) {
        const auto candidate =
            base / std::format("cmdly-history-{}-{}", std::random_device{}(), static_cast<unsigned long>(attempt));
        if (std::filesystem::create_directory(candidate, error)) return candidate;
        error.clear();
    }
    return {};
}

}   // namespace

UTest empty_history{"a new history is empty", [] {
                        skl::cmdly::MemoryHistory history;
                        expect(eq(history.length(), 0U));
                    }};

UTest insert_history{"insert stores a line", [] {
                         skl::cmdly::MemoryHistory history;
                         history.insert("test");
                         expect(eq(history.length(), 1U));
                         expect(eq(history.next(), "test"));
                     }};

UTest walk_history{"next and prev walk the stored lines", [] {
                       skl::cmdly::MemoryHistory history;
                       history.insert("test1");
                       history.insert("test2");
                       history.insert("test3");
                       expect(eq(history.length(), 3U));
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
                         expect(eq(history.length(), 3U));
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
                            expect(eq(history.length(), 2U));
                            expect(eq(history.next(), "one"));
                            expect(eq(history.next(), "two"));
                        }};

UTest file_history_round_trip{"FileHistory saves and loads lines", [] {
                                  const auto path = make_temp_directory();
                                  expect(fatal(!path.empty()));
                                  const auto file = path / "history";

                                  skl::cmdly::FileHistory history(file);
                                  expect(history.load().has_value());
                                  history.insert("first");
                                  history.insert("second");
                                  expect(history.save().has_value());

                                  skl::cmdly::FileHistory loaded(file);
                                  expect(loaded.load().has_value());
                                  expect(fatal(eq(loaded.length(), 2U)));
                                  expect(eq(loaded.next(), "second"));
                                  expect(eq(loaded.next(), "first"));

                                  std::error_code cleanup;
                                  std::filesystem::remove_all(path, cleanup);
                                  expect(!cleanup);
                              }};

UTest file_history_save_failure_keeps_data{
    "a failed save does not replace the existing file", [] {
        const auto path = make_temp_directory();
        expect(fatal(!path.empty()));
        const auto file = path / "history";
        {
            std::ofstream out(file);
            out << "preserved\n";
        }

        skl::cmdly::FileHistory history(path / "missing" / "history");
        history.insert("new command");
        const auto saved = history.save();
        expect(!saved);
#ifndef _WIN32
        expect(eq(int(saved.error().code().value()), int(std::errc::no_such_file_or_directory)));
#endif

        {
            std::ifstream in(file);
            std::string line;
            expect(fatal(static_cast<bool>(std::getline(in, line))));
            expect(eq(line, "preserved"));
        }

        std::error_code cleanup;
        std::filesystem::remove_all(path, cleanup);
        expect(!cleanup);
    }};

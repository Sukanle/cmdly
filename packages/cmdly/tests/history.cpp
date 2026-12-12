/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import skl.cmdly;
import mcpplibs.mtest;

using mcpplibs::mtest::eq;
using mcpplibs::mtest::expect;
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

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
using mcpplibs::mtest::UTest;

UTest io_error_code{"IOError keeps a system error code", [] {
                        const std::error_code code(5, std::system_category());
                        const skl::cmdly::IOError error(code, "write failed");

                        expect(eq(error.code(), code));
                        expect(eq(std::string(error.what()), "write failed"));
                    }};

UTest io_error_default_code{"IOError built from a message uses io_error", [] {
                                const skl::cmdly::IOError error("write failed");

                                expect(eq(error.code(), std::make_error_code(std::errc::io_error)));
                            }};

UTest cursor_error_code{"CursorError uses protocol_error", [] {
                            const skl::cmdly::CursorError error("bad cursor position");

                            expect(eq(error.code(), std::make_error_code(std::errc::protocol_error)));
                        }};

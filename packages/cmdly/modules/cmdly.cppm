/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

// The cmdly umbrella module. Import this to get the whole line-editor API;
// each logical part is also available as a named partition of the same module.
export module skl.cmdly;

export import :exception;
export import :formatter;
export import :string;
export import :utf8;
export import :key;
export import :key_decoder;
export import :style;
export import :highlighter;
export import :io;
export import :line_renderer;
export import :line;
export import :cursor;
export import :listener;
export import :history;
export import :completion;
export import :terminal;

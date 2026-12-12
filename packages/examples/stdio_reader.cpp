/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import std.compat;
import skl.cmdly;

using namespace skl::cmdly;

int main() {
    std::println("Welcome to STDIO Reader!");
    std::println("Press various key combinations to see result");
    std::println("To quit press <CTRL+C>");

    auto io = std::make_unique<StandardIO>();

    for (;;) {
        auto key = io->getKey();
        std::println("{}", key.info());
        if (key == Key::Ctrl('c')) {
            break;
        }
    }

    return 0;
}

/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import std.compat;
import skl.cmdly;

using namespace skl::cmdly;

int main() {
    const auto terminal = std::make_unique<Terminal>();

    if (terminal->io()->isInteractive()) {
        std::println("Welcome to Basic Console!");
        std::println("To quit type \"exit\" or press <CTRL+D>");
    }

    for (;;) {
        auto line = terminal->readLine("console> ");
        if (!line) {
            std::println(std::cerr, "readLine failed: {}", line.error().what());
            break;
        }
        if (terminal->endOfInput() && line->empty()) {
            break;
        }

        std::println("line={}", *line);
        if (*line == "exit") {
            std::println("bye!");
            break;
        }
    }

    return 0;
}

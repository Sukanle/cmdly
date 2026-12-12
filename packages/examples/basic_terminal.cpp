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
        std::cout << "Welcome to Basic Console!" << std::endl;
        std::cout << "To quit type \"exit\" or press <CTRL+D>" << std::endl;
    }

    for (;;) {
        auto line = terminal->readLine("console> ");
        if (terminal->endOfInput() && line.empty()) {
            break;
        }

        std::cout << "line=" << line << std::endl;
        if (line == "exit") {
            std::cout << "bye!" << std::endl;
            break;
        }
    }

    return 0;
}

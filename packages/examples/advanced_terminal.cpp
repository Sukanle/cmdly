/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

import std.compat;
import skl.cmdly;
import fmt;

int main() {
    fmt::print("Welcome to Advanced Console!\n");
    fmt::print("To quit type \"exit\" or press <CTRL+C>\n");

    auto io = std::make_shared<skl::cmdly::StandardIO>();
    auto history = std::make_shared<skl::cmdly::MemoryHistory>();
    auto completion = std::make_shared<skl::cmdly::Completion>();
    auto terminal = std::make_unique<skl::cmdly::Terminal>(io, history, completion);

    terminal->setPromptStyle(skl::cmdly::TextStyle(skl::cmdly::Color::Green));
    terminal->setLineStyle(skl::cmdly::TextStyle(skl::cmdly::Color::Blue));
    terminal->setCursorStyle(skl::cmdly::CursorStyle(skl::cmdly::RgbColor::Red));

    terminal->onKeyPressed(
        skl::cmdly::Key::Ctrl('h'), [](const skl::cmdly::Key &, skl::cmdly::Line &line, skl::cmdly::Cursor &, skl::cmdly::Terminal &terminal) {
            terminal.writeText("\nhello!\n", skl::cmdly::TextStyle(skl::cmdly::Color::Red));
            line.update();
            return skl::cmdly::KeyPressed::Status::CONTINUE;
        });

    terminal->onLineEntered([](const std::string &line, skl::cmdly::Terminal &terminal) {
        if (line == "help") {
            terminal.writeText("Allowed commands:\n");
            terminal.writeText("  help - show this help\n");
            terminal.writeText("  echo - echo intput\n");
            terminal.writeText("  exit - quit terminal\n");
            return skl::cmdly::LineEntered::Status::CONTINUE;
        }
        return skl::cmdly::LineEntered::Status::OK;
    });
    completion->insert("help");

    terminal->onLineEntered([](const std::string &line, skl::cmdly::Terminal &terminal) {
        if (line.starts_with("echo")) {
            terminal.writeText(line.substr(5) + "\n");
            return skl::cmdly::LineEntered::Status::CONTINUE;
        }
        return skl::cmdly::LineEntered::Status::OK;
    });
    completion->insert("echo");

    terminal->onLineChanged([](const std::string &content, skl::cmdly::Line &line, skl::cmdly::Cursor &, skl::cmdly::Terminal &) {
        if (content == "red") {
            line.setContentStyle(skl::cmdly::TextStyle(skl::cmdly::Color::Red));
            line.update();
        } else if (content == "blue") {
            line.setContentStyle(skl::cmdly::TextStyle(skl::cmdly::Color::Blue));
            line.update();
        } else if (content == "green") {
            line.setContentStyle(skl::cmdly::TextStyle(skl::cmdly::Color::Green));
            line.update();
        }
        return skl::cmdly::LineChanged::Status::OK;
    });

    terminal->run("console> ");
    terminal->resetStyle();

    return 0;
}

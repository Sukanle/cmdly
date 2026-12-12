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
    auto io = std::make_shared<StandardIO>();
    auto history = std::make_shared<MemoryHistory>();
    auto completion = std::make_shared<Completion>();
    const auto terminal = std::make_unique<Terminal>(io, history, completion);

    if (io->isInteractive()) {
        std::println("Welcome to Advanced Console!");
        std::println("To quit type \"exit\" or press <CTRL+D>");
        std::println("Press <CTRL+C> to discard the current line");
    }

    terminal->setPromptStyle(TextStyle(Color::Green));
    terminal->setLineStyle(TextStyle(Color::Blue));
    terminal->setCursorStyle(CursorStyle(RgbColor::Red));
    terminal->setAutosuggestionsEnabled(true);
    terminal->setHighlighter(highlighters::python);

    terminal->onKeyPressed(Key::Ctrl('h'), [](const Key &, Line &line, const Cursor &, const Terminal &term) {
        // Erase the input line first, otherwise the message printed below would
        // leave a stale copy of it behind.
        term.writeText("\r\033[K");
        term.writeText("hello!\n", TextStyle(Color::Red));
        // The message moved the terminal cursor to another row, so tell the
        // renderer that the next redraw starts from the current row.
        line.rebaseToCurrentRow();
        line.update();
        return KeyPressedListener::Status::CONTINUE;
    });

    terminal->onLineEntered([](const std::string &line, const Terminal &term) {
        if (line == "help") {
            term.writeText("Allowed commands:\n");
            term.writeText("  help - show this help\n");
            term.writeText("  node status <id> - show a demo node status\n");
            term.writeText("  node restart <id> - simulate a node restart\n");
            term.writeText("  exit - quit terminal\n");
            return LineEnteredListener::Status::CONTINUE;
        }
        if (line.starts_with("node status ")) {
            term.writeText("Demo status for " + line.substr(12) + ": OK\n");
            return LineEnteredListener::Status::CONTINUE;
        }
        if (line.starts_with("node restart ")) {
            term.writeText("Demo restart requested for " + line.substr(13) + "\n");
            return LineEnteredListener::Status::CONTINUE;
        }
        return LineEnteredListener::Status::OK;
    });
    completion->insert({"help", "node"});
    completion->setArgumentHandler([](const Completion::Context &ctx) {
        if (!ctx.line.starts_with("node ")) return std::vector<std::string>{};

        if (ctx.token_start == 5) {
            return std::vector<std::string>{"restart", "status"};
        }
        if (ctx.line.starts_with("node restart ") || ctx.line.starts_with("node status ")) {
            return std::vector<std::string>{"rx_01", "rx_02", "rx_backup"};
        }
        return std::vector<std::string>{};
    });

    terminal->onLineChanged([](const std::string &content, Line &line, const Cursor &, const Terminal &) {
        if (content == "red") {
            line.setContentStyle(TextStyle(Color::Red));
            line.update();
        } else if (content == "blue") {
            line.setContentStyle(TextStyle(Color::Blue));
            line.update();
        } else if (content == "green") {
            line.setContentStyle(TextStyle(Color::Green));
            line.update();
        }
        return LineChangedListener::Status::OK;
    });

    if (const auto result = terminal->run("console> "); !result) {
        std::println(std::cerr, "run failed: {}", result.error().what());
    }
    terminal->resetStyle();

    return 0;
}

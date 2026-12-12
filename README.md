# Cmdly

Cmdly is a C++ library for building interactive command-line editors, reminiscent of popular tools like bash's readline or zsh's zle. It targets POSIX terminals (Linux, macOS and similar systems) and can also read commands from pipes and redirected files. It is distributed as a C++23 module and built with [mcpp](https://github.com/mcpp-community/mcpp).

Current release: **2.0.0**. See [CHANGELOG.md](CHANGELOG.md) for the changes in each version.

- `Commercial-Ready`: Cmdly is open-source and free for use in commercial projects, making it an ideal choice for both personal and business applications.

- `Easy Integration`: Integration with existing projects is easy: import the `skl.cmdly` module in a C++23 module project and add `cmdly.cmdly` as a dependency.

- `Simple API`: Cmdly exposes a robust API that helps developers to create and customize interfaces with ease, while command parsing and execution stay in the host application.

## Features

- Interactive line editing with cursor navigation, word operations, and Emacs-style shortcuts.
- UTF-8 input and display-width-aware rendering, including common combining-character and emoji sequences.
- In-memory or file-backed command history with incremental reverse search (`Ctrl+R`).
- Inline autosuggestions from command history, accepted with `Right` or `End`.
- Live Python/Bash-like syntax highlighting, with a replaceable highlighter callback.
- Command-name completion with `Tab`, plus optional context-aware argument completion.
- Single-line bracketed paste, with a configurable input-size limit.
- Configurable prompt, input text, and cursor styles.
- Key-pressed, line-changed, and line-entered callbacks.
- Automatic non-interactive input handling without raw mode, ANSI prompts, or terminal editing.
- Explicit line-read results for accepted input, interruption, and EOF, returned as `std::expected`.

## Requirements

|                 |                                                                                                                   |
| --------------- | ----------------------------------------------------------------------------------------------------------------- |
| C++ standard    | C++23 with modules                                                                                                |
| Package manager | [mcpp](https://github.com/mcpp-community/mcpp) (installed through [xlings](https://github.com/openxlings/xlings)) |
| Compiler        | the mcpp toolchain (GCC 14+ or Clang 18+ modules support)                                                         |
| Platform        | Linux, macOS and other POSIX systems; Windows 10 (1607) or newer                                                  |

On Windows, `StandardIO` talks to the console through the Win32 API and switches the console to its raw mode equivalent, so it needs Windows 10 (1607) or newer for full functionality. Windows Terminal and recent `conhost` builds support the virtual terminal sequences the library relies on for colors, cursor handling and key reading.

## Layout

The repository is a virtual mcpp workspace:

```text
cmdly/
├── mcpp.toml                 # workspace members
├── packages/
│   ├── cmdly/
│   │   ├── mcpp.toml         # the cmdly.cmdly package
│   │   ├── modules/          # one module partition per .cppm
│   │   ├── src/              # implementation units of module skl.cmdly
│   │   └── README.md
│   ├── examples/             # runnable example programs
│   └── tests/                # mcpplibs.mtest cases and test doubles
```

## Dependencies

| Package                                                     | Version  | Required   | Used for   |
| ----------------------------------------------------------- | -------- | ---------- | ---------- |
| [`mcpplibs.mtest`](https://github.com/mcpp-community/mtest) | `0.11.3` | tests only | test cases |

Formatting uses the C++23 standard library (`std::format`, `std::print`), so there is no runtime dependency. `mcpplibs.mtest` is resolved by mcpp for `mcpp test`; there is no CMake, vcpkg or system package step.

## Building

```sh
git clone https://github.com/Sukanle/cmdly.git
cd cmdly

mcpp build          # the workspace: library and examples
mcpp test           # the test suite
```

To build only the library:

```sh
mcpp build -p cmdly.cmdly
```

Running an example:

```sh
mcpp run -p cmdly-examples basic          # or: advanced, stdio-reader
```

The Windows branches can be type-checked on Linux with Zig (no Windows SDK needed):

```sh
./scripts/check-windows-cross.sh
```

## Using the module

Add the package to an mcpp project:

```toml
[dependencies]
cmdly.cmdly = { path = "path/to/cmdly/packages/cmdly" }
```

Then import the umbrella module, or a single partition:

```cpp
import skl.cmdly;          // everything
// import skl.cmdly:key;   // only the partition you need
```

All types live in the `skl::cmdly` namespace.

### Key reading example

```cpp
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
        if (key == Key::Ctrl('c')) break;
    }

    return 0;
}
```

### Basic terminal example

```cpp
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
        if (terminal->endOfInput() && line->empty()) break;

        std::println("line={}", *line);
        if (*line == "exit") {
            std::println("bye!");
            break;
        }
    }

    return 0;
}
```

### Advanced example

```cpp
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
    }

    terminal->setPromptStyle(TextStyle(Color::Green));
    terminal->setLineStyle(TextStyle(Color::Blue));
    terminal->setCursorStyle(CursorStyle(RgbColor::Red));
    terminal->setAutosuggestionsEnabled(true);
    terminal->setHighlighter(highlighters::python);

    terminal->onKeyPressed(Key::Ctrl('h'), [](const Key &, Line &line, const Cursor &, const Terminal &term) {
        // Erase the input line first, otherwise the message would leave a
        // stale copy of it behind.
        term.writeText("\r\033[K");
        term.writeText("hello!\n", TextStyle(Color::Red));
        // The message moved the cursor to another row; the next redraw starts
        // from the current row.
        line.rebaseToCurrentRow();
        line.update();
        return KeyPressedListener::Status::CONTINUE;
    });

    terminal->onLineEntered([](const std::string &line, const Terminal &term) {
        if (line == "help") {
            term.writeText("Allowed commands:\n  help\n  exit\n");
            return LineEnteredListener::Status::CONTINUE;
        }
        return LineEnteredListener::Status::OK;
    });

    completion->insert({"help", "exit"});

    terminal->run("console> ");
    terminal->resetStyle();

    return 0;
}
```

The complete programs are in `packages/examples/`.

## Keyboard shortcuts

| Shortcut                    | Action                                                           |
| --------------------------- | ---------------------------------------------------------------- |
| `Left` / `Right`            | Move by one character cluster                                    |
| `Home` / `End`              | Move to the beginning / end of the line                          |
| `Ctrl+A` / `Ctrl+E`         | Move to the beginning / end of the line                          |
| `Ctrl+B` / `Ctrl+F`         | Move backward / forward by one character cluster                 |
| `Alt+B` / `Alt+F`           | Move backward / forward by one word                              |
| `Backspace` / `Delete`      | Delete the previous / next character cluster                     |
| `Ctrl+W`                    | Kill the previous word                                           |
| `Alt+D`                     | Kill the next word                                               |
| `Ctrl+U` / `Ctrl+K`         | Kill from the cursor to the beginning / end of the line          |
| `Ctrl+Y`                    | Yank (restore) the most recently killed text                     |
| `Ctrl+L`                    | Clear the screen and redraw the input line                       |
| `Up` / `Down`               | Navigate command history                                         |
| `Ctrl+R`                    | Incremental reverse history search                               |
| `Right` / `End` at line end | Accept a visible history suggestion                              |
| `Tab`                       | Complete a command name                                          |
| `Enter`                     | Accept the current line                                          |
| `Ctrl+C`                    | Cancel the current line without adding it to history             |
| `Ctrl+D`                    | Signal EOF on an empty line; otherwise delete the next character |

Consecutive kill commands accumulate their deleted text for `Ctrl+Y`. Word navigation treats ASCII letters, digits, underscores, and non-ASCII characters as word characters; punctuation acts as a separator.

### History search

Press `Ctrl+R` and type a substring to search from the newest history entry toward older entries. Press `Ctrl+R` again for the next match and `Backspace` to change the query. `Enter` accepts the current match; arrow keys can accept it for further editing. `Esc` or `Ctrl+G` cancels the search and restores the unfinished line. `Ctrl+C` interrupts the entire input line.

### Inline autosuggestions

When the cursor is at the end of a nonempty line, Cmdly looks for the most recent history entry beginning with the typed text. The remaining suffix is shown with faint text styling, without changing the input buffer. Press `Right` or `End` to accept the entire suffix; `Enter` runs only the text you actually typed. Suggestions disappear when moving the cursor into the line or when entering reverse history search.

Autosuggestions are enabled by default. Disable them with `terminal.setAutosuggestionsEnabled(false)`.

### Syntax highlighting

Highlighting is off by default. Select the built-in Python-like or Bash-like tokenizer, or supply your own callback:

```cpp
terminal.setHighlighter(skl::cmdly::highlighters::python); // Python-like
terminal.setHighlighter(skl::cmdly::highlighters::bash);   // Bash-like
terminal.setHighlighter({});                               // disable

terminal.setHighlighter([](const std::string &input) {
    return std::vector<skl::cmdly::HighlightSpan>{
        {0, std::min<std::size_t>(input.size(), 3), skl::cmdly::TextStyle(skl::cmdly::Color::Cyan)}
    };
});
```

The built-in tokenizers color identifiers, scoped names, numbers, quoted strings, function names followed by `(`, and comments beginning with `#`. They are lightweight tokenizers, not Python or Bash parsers; they do not validate expressions or execute commands.

Each `HighlightSpan` uses byte offsets into the unmodified UTF-8 input. Spans must be ordered, non-overlapping, and aligned to UTF-8 grapheme cluster boundaries. Invalid spans are ignored by the renderer. Highlighting affects display only; history, cursor positions, autosuggestions, and submitted command text remain unchanged.

## Completion and callbacks

```cpp
auto completion = std::make_shared<skl::cmdly::Completion>();
completion->insert({"help", "status", "restart"});
completion->setArgumentHandler([](const skl::cmdly::Completion::Context &ctx) {
    if (ctx.line.starts_with("restart ")) {
        return std::vector<std::string>{"rx_01", "rx_02", "rx_backup"};
    }
    return std::vector<std::string>{};
});
```

The built-in static provider contains command names, not argument values: `sta<Tab>` may complete to `status `, but `Tab` after `status ` does not suggest command names again. `Context` provides the full `line`, byte-based `cursor`, `token_start`, `token_end`, and the token `prefix` before the cursor; the argument handler's candidates are filtered by prefix and replace only the current token.

## Persistent history

```cpp
auto history = std::make_shared<skl::cmdly::FileHistory>(".cmdly_history", 500);
if (const auto loaded = history->load(); !loaded) {
    std::println(std::cerr, "history: {}", loaded.error().what());
}

auto terminal = std::make_unique<skl::cmdly::Terminal>(
    std::make_shared<skl::cmdly::StandardIO>(), history);
if (const auto result = terminal->run("console> "); !result) {
    std::println(std::cerr, "terminal: {}", result.error().what());
}
if (const auto saved = history->save(); !saved) {
    std::println(std::cerr, "history: {}", saved.error().what());
}
```

`FileHistory::load()` accepts a missing file on first use. `load()` and `save()` report failures as `std::expected<void, skl::cmdly::IOError>` instead of throwing; the error carries both `what()` and a `std::error_code`. Saving writes a temporary file in the same directory and replaces the destination in one step (`mkstemp`/`rename` on POSIX, `GetTempFileNameW`/`MoveFileExW` on Windows), so a failed write cannot truncate existing history.

## Pipes and redirected input

Cmdly detects whether input and output are terminals. For non-interactive streams it reads newline-delimited commands without enabling raw mode or emitting prompts and ANSI editing sequences. A final line without a trailing newline is also accepted.

```sh
printf 'help\nexit\n' | ./build/examples/advanced_terminal
./build/examples/advanced_terminal < commands.txt
```

Print banners only when `io->isInteractive()` is true.

## Input and terminal notes

- `StandardIO` uses POSIX `termios`, `poll`, and terminal escape sequences for interactive editing; on Windows it drives the console through the Win32 API instead.
- The renderer never asks the terminal for its cursor position; it tracks the drawn rows and moves relatively, so terminals that do not answer DSR work.
- Bracketed paste is sanitized to a single line. The default maximum accepted paste is 1 MiB; oversized pastes are discarded.
- Unicode cluster handling covers common terminal cases, but is not a complete implementation of Unicode grapheme segmentation (UAX #29). Rendering can differ between terminal emulators.
- `Ctrl+C` cancels the current edit in raw mode; it does not automatically terminate the application. `Ctrl+D` on an empty line or stream EOF ends `terminal.run()`.
- Failures are reported as `std::expected`: `readLine()`, `run()` and the history load/save calls never throw. Only the low-level transport (`IO::write()`, and the `Terminal` helpers that draw through it such as `writeText()`) still raises `IOError`, because a write failure aborts the drawing in progress.

## Module partitions

| Partition                 | Contents                                                                       |
| ------------------------- | ------------------------------------------------------------------------------ |
| `skl.cmdly:exception`     | `CmdlyError`, `IOError`, `CursorError` with `std::error_code`                  |
| `skl.cmdly:formatter`     | `StringLikeFormatter` for `std::format`                                        |
| `skl.cmdly:utf8`          | UTF-8 decoding, cluster and display-width helpers                              |
| `skl.cmdly:key`           | `Key` and the built-in key constants                                           |
| `skl.cmdly:key_decoder`   | `KeyDecoder` (escape sequences, UTF-8, bracketed paste)                        |
| `skl.cmdly:style`         | `Color`, `RgbColor`, `TextStyle`, `CursorStyle`                                |
| `skl.cmdly:highlighter`   | `HighlightSpan`, `Highlighter`, `highlighters::none/python/bash`               |
| `skl.cmdly:io`            | `IO`, `StandardIO`, `DummyIO`, `Size`                                          |
| `skl.cmdly:line_renderer` | `LineRenderer`                                                                 |
| `skl.cmdly:line`          | `Line`                                                                         |
| `skl.cmdly:cursor`        | `Cursor`                                                                       |
| `skl.cmdly:listener`      | `Listener`, `KeyPressedListener`, `LineChangedListener`, `LineEnteredListener` |
| `skl.cmdly:history`       | `History`, `MemoryHistory`, `FileHistory`                                      |
| `skl.cmdly:completion`    | `Completion`                                                                   |
| `skl.cmdly:terminal`      | `Terminal`, `ReadLineResult`                                                   |

## License

Licensed under the [Apache License, Version 2.0](LICENSE).

This project is a fork of [lpodkalicki/cmdly](https://github.com/lpodkalicki/cmdly). Portions of the original code remain under the BSD 3-Clause License (see [LICENSE-BSD](LICENSE-BSD)), Copyright (c) 2023, Łukasz Podkalicki.

# Cmdly

Cmdly is an C++ project designed for creating a versatile line editor, reminiscent of popular tools like bash's readline or zsh's zle. This project is crafted to offer a seamless and interactive command-line editing experience. It is distributed as a C++23 module and built with [mcpp](https://github.com/mcpp-community/mcpp).

* `Commercial-Ready`: Cmdly is open-source and free for use in commercial projects, making it an ideal choice for both personal and business applications.

* `Easy Integration`: Integration with existing projects is easy: import the `cmdly` module in a C++23 module project and add `cmdly.cmdly` as a dependency.

* `Simple API`: Cmdly exposes a robust API that helps developers to create and customize interfaces with ease. This API is designed to facilitate the creation of feature-rich command-line interfaces for applications.

Cmdly empowers developers to build dynamic, customizable, command-line interfaces, ensuring a user-friendly and interactive experience for your software users.

## Features
* key reading (ascii sequence codes) and key binding to function
* line reading and line editing
* history (in-memory or file-based)
* basic auto-completion
* event emitting such as key-pressed, line-changed, line-entered
* support colourful prompt (text style, cursor style)

## Planned Features
* bash-style search <CTRL+R>
* word highlighting
* some more default key-bindings (CTRL+B, CTRL+F, etc.)
* support for internal environment variables

Something is missing here? Let me know!

## Requirements

| | |
|---|---|
| C++ standard | C++23 with modules |
| Package manager | [mcpp](https://github.com/mcpp-community/mcpp) (installed through [xlings](https://github.com/openxlings/xlings)) |
| Compiler | the mcpp toolchain (GCC 14+ or Clang 18+ modules support) |
| Platform | Linux (the line editor uses POSIX terminals) |

## Layout

The repository is a virtual mcpp workspace. The library itself lives in
`packages/`, and each module partition is one `.cppm` file:

```text
cmdly/
├── mcpp.toml                 # workspace members
├── packages/
│   └── cmdly/
│       ├── mcpp.toml         # the cmdly.cmdly package
│       ├── modules/
│       │   ├── cmdly.cppm    # umbrella module
│       │   ├── exception.cppm
│       │   ├── formatter.cppm
│       │   ├── key.cppm
│       │   ├── style.cppm
│       │   ├── io.cppm
│       │   ├── line.cppm
│       │   ├── cursor.cppm
│       │   ├── listener.cppm
│       │   ├── history.cppm
│       │   ├── completion.cppm
│       │   └── terminal.cppm
│       ├── src/              # implementation units of module cmdly
│       └── tests/            # mcpplibs.mtest cases
└── examples/                 # runnable example programs
```

## Dependencies

| Package | Version | Required | Used for |
|---|---|---|---|
| [`fmtlib.fmt`](https://fmt.dev) | `12.2.1` | yes | string formatting and the `fmt` module |
| [`mcpplibs.mtest`](https://github.com/mcpp-community/mtest) | `0.11.3` | tests only | test cases |

Both are resolved by mcpp; there is no CMake, vcpkg or system package step.

## Building

```sh
git clone https://github.com/Sukanle/cmdly.git
cd cmdly

mcpp build --workspace     # the library
mcpp test --workspace      # the library tests
```

To build only the library:

```sh
mcpp build -p cmdly.cmdly
mcpp test  -p cmdly.cmdly
```

Running an example (the examples are a standalone project, so that the
library workspace stays free of test-less members):

```sh
cd examples
mcpp run basic          # or: advanced, stdio-reader
```

## Using the module

Add the package to an mcpp project:

```toml
[dependencies]
cmdly.cmdly = { path = "path/to/cmdly/packages/cmdly" }
```

Then import the umbrella module, or a single partition:

```cpp
import cmdly;          // everything
// import cmdly:key;   // only the partition you need
```

### Key reading example

```cpp
import cmdly;
import fmt;

int main() {
    fmt::print("Welcome to STDIO Reader!\n");
    fmt::print("Press various key combinations to see result\n");
    fmt::print("To quit press <CTRL+C>\n");

    auto io = std::make_unique<cmdly::StandardIO>();

    while (true) {
        auto key = io->getKey();
        fmt::print("{}\n", key.info());
        if (key == cmdly::Key::Ctrl('c')) break;
    }

    return 0;
}
```

### Basic terminal example

```cpp
import cmdly;
import fmt;

int main() {
    fmt::print("Welcome to Basic Console!\n");
    fmt::print("To quit type \"exit\" or press <CTRL+C>\n");

    auto terminal = std::make_unique<cmdly::Terminal>();

    while (true) {
        auto line = terminal->readLine("console> ");
        fmt::print("line={}\n", line);
        if (line == "exit") {
            fmt::print("bye!\n");
            break;
        }
    }

    return 0;
}
```

### Advanced example

```cpp
import cmdly;
import fmt;

int main() {
    fmt::print("Welcome to Advanced Console!\n");

    auto io = std::make_shared<cmdly::StandardIO>();
    auto history = std::make_shared<cmdly::MemoryHistory>();
    auto completion = std::make_shared<cmdly::Completion>();
    auto terminal = std::make_unique<cmdly::Terminal>(io, history, completion);

    terminal->setPromptStyle(cmdly::TextStyle(cmdly::Color::Green));
    terminal->setLineStyle(cmdly::TextStyle(cmdly::Color::Blue));
    terminal->setCursorStyle(cmdly::CursorStyle(cmdly::RgbColor::Red));

    terminal->onKeyPressed(
        cmdly::Key::Ctrl('h'), [](const cmdly::Key &, cmdly::Line &line, cmdly::Cursor &, cmdly::Terminal &terminal) {
            terminal.writeText("\nhello!\n", cmdly::TextStyle(cmdly::Color::Red));
            line.update();
            return cmdly::KeyPressed::Status::CONTINUE;
        });

    terminal->onLineEntered([](const std::string &line, cmdly::Terminal &terminal) {
        if (line == "help") {
            terminal.writeText("Allowed commands:\n");
            terminal.writeText("  help - show this help\n");
            terminal.writeText("  echo - echo input\n");
            terminal.writeText("  exit - quit terminal\n");
            return cmdly::LineEntered::Status::CONTINUE;
        }
        return cmdly::LineEntered::Status::OK;
    });
    completion->insert("help");

    terminal->onLineEntered([](const std::string &line, cmdly::Terminal &terminal) {
        if (line.starts_with("echo")) {
            terminal.writeText(line.substr(5) + "\n");
            return cmdly::LineEntered::Status::CONTINUE;
        }
        return cmdly::LineEntered::Status::OK;
    });
    completion->insert("echo");

    terminal->run("console> ");
    terminal->resetStyle();

    return 0;
}
```

The complete programs are in `examples/`.

## Module partitions

| Partition | Contents |
|---|---|
| `cmdly:exception` | `CmdlyError`, `IOError`, `CursorError` |
| `cmdly:formatter` | `StringLikeFormatter` for fmt |
| `cmdly:key` | `Key` and the built-in key constants |
| `cmdly:style` | `Color`, `RgbColor`, `TextStyle`, `CursorStyle` |
| `cmdly:io` | `IO`, `StandardIO`, `DummyIO` |
| `cmdly:line` | `Line` |
| `cmdly:cursor` | `Cursor` |
| `cmdly:listener` | `Listener`, `KeyPressed`, `LineChanged`, `LineEntered` |
| `cmdly:history` | `History`, `MemoryHistory`, `FileHistory` |
| `cmdly:completion` | `Completion` |
| `cmdly:terminal` | `Terminal` |

## License

Licensed under the [Apache License, Version 2.0](LICENSE).

This project is a fork of [lpodkalicki/cmdly](https://github.com/lpodkalicki/cmdly).
Portions of the original code remain under the BSD 3-Clause License
(see [LICENSE-BSD](LICENSE-BSD)), Copyright (c) 2023, Łukasz Podkalicki.

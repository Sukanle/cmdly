# Cmdly

Cmdly 是一个 C++ 项目，旨在打造一个通用的行编辑器（line editor），其体验类似于 bash 的 readline 或 zsh 的 zle 等流行工具。该项目致力于提供流畅且可交互的命令行编辑体验。它支持 C++17 或更高标准，从而与现代开发实践保持兼容。

- `面向商业`：Cmdly 是开源的，并且可免费用于商业项目，因此无论个人还是企业应用，它都是理想的选择。

- `易于集成`：凭借结构清晰、可扩展的设计，将其集成到现有项目中非常简单。你可以轻松地把 Cmdly 纳入你的软件技术栈，而无需进行大量修改。

- `简洁的 API`：Cmdly 提供了强大而完善的 API，帮助开发者轻松创建和定制界面。该 API 旨在为应用程序开发功能丰富的命令行界面提供便利。

Cmdly 让开发者能够构建动态、可定制、交互式的命令行界面，为你的软件用户带来友好且可交互的使用体验。

## 功能特性

- 按键读取（ASCII 序列码）以及按键到函数的绑定
- 行读取与行编辑
- 历史记录（内存存储或基于文件）
- 基础的自动补全
- 事件机制，例如按键按下（key-pressed）、行内容变化（line-changed）、行提交（line-entered）
- 支持彩色提示符（文本样式、光标样式）

## 计划中的特性

- bash 风格的搜索 <CTRL+R>
- 单词高亮
- 更多默认按键绑定（CTRL+B、CTRL+F 等）
- 支持内部环境变量

还缺少什么功能吗？欢迎告诉我！

## 环境要求

|          |                                                          |
| -------- | -------------------------------------------------------- |
| C++ 标准 | C++17 或更高                                             |
| CMake    | 4.0 或更高                                               |
| 编译器   | 任何支持 C++17 的编译器（GCC 8+、Clang 7+、MSVC 19.14+） |
| 构建系统 | 任何 CMake 支持的生成器（Makefiles、Ninja 等）           |
| 平台     | Linux、macOS、Windows                                    |

在 Windows 上，`StandardIO` 通过 Win32 API 与控制台交互，并将控制台切换到等效的原始（raw）模式，因此要获得完整功能需要 Windows 10（1607）或更高版本。Windows Terminal 以及较新的 `conhost` 版本都支持该库所依赖的虚拟终端序列（用于颜色、光标处理以及按键读取）。

## 依赖

| 包                                                 | 版本        | 是否必需   | 用途                   | 安装方式                                                           |
| -------------------------------------------------- | ----------- | ---------- | ---------------------- | ------------------------------------------------------------------ |
| [fmt](https://fmt.dev)                             | 5.0 或更高  | 是         | 各处使用的字符串格式化 | `brew install fmt`、`apt install libfmt-dev`、`vcpkg install fmt`  |
| [googletest](https://github.com/google/googletest) | 1.10 或更高 | 仅测试需要 | 单元测试框架与 mock    | `brew install googletest`、`apt install libgtest-dev libgmock-dev` |

fmt 5.0 的下限是代码实际所需的最低版本：`fmt::format`、`fmt::format_to`、`fmt::to_string`、`fmt::print`、`fmt::memory_buffer` 以及 `fmt::formatter<std::string>` 自 fmt 5.0 起就全部可用。项目有意避免使用三个较新的 API：

- `fmt::println()`（fmt 9.1）——示例改为把 `\n` 写进格式字符串中
- `fmt::ostream_formatter`（fmt 9.0）——`libcmdly/include/cmdly/formatter.h` 中的 `cmdly::StringLikeFormatter` 直接格式化 `str()` 成员，而每个 cmdly 转义序列类型都是通过它来渲染自身的
- `fmt::appender`（fmt 8.1）——`memory_buffer` 不再是输出迭代器，因此改用 `std::back_inserter`，它可在所有 fmt 版本上工作

googletest 1.10 的下限来自 `libcmdly/tests/helpers/io_mock.h` 中使用的 `MOCK_METHOD(..., (override, const))` 形式。

`fmt` 通过 `find_package(fmt)` 查找，因此请将其安装到标准前缀路径，或让 CMake 指向已有的安装位置：

```sh
$ cmake .. -DFMT_ROOT=/opt/homebrew/opt/fmt
$ cmake .. -DCMAKE_PREFIX_PATH=/opt/homebrew
```

如果你使用 `BUILD_TESTING=1` 进行构建，那么 googletest 和 googlemock 也必须能被 CMake 发现（即在 `CMAKE_PREFIX_PATH` 列出的某个前缀中存在 `GTestConfig.cmake` / `libgmock.a`）。

## 构建

```sh
$ git clone https://github.com/Sukanle/cmdly.git
$ cd cmdly
$ mkdir build
$ cd build
$ cmake ../ -DBUILD_TESTING=1 -DBUILD_EXAMPLES=1
$ make
```

在 Windows 上的步骤相同，只是生成器/编译器不同：

```powershell
> git clone https://github.com/Sukanle/cmdly.git
> cd cmdly
> cmake -B build -DBUILD_TESTING=1 -DBUILD_EXAMPLES=1
> cmake --build build --config Release
```

在 Visual Studio 开发者提示符下构建时，MSVC 可直接使用。使用 MinGW/Ninja 时，请显式指定工具链，例如 `-G Ninja -DCMAKE_CXX_COMPILER=g++`。

构建选项：

| 选项             | 默认值 | 说明                                     |
| ---------------- | ------ | ---------------------------------------- |
| `BUILD_TESTING`  | `OFF`  | 构建单元测试，需要 googletest/googlemock |
| `BUILD_EXAMPLES` | `OFF`  | 构建 `examples/` 中的程序                |

## 按键读取示例

```cpp
#include "cmdly/io.h"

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

## 基础终端示例

```cpp
#include <memory>
#include "cmdly/terminal.h"

int main() {
    fmt::print("Welcome to Basic  Console!\n");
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

## 更高级的示例

```cpp
#include "cmdly/terminal.h"
#include <memory>

int main() {
    fmt::print("Welcome to Advanced Console!\n");
    fmt::print("To quit type \"exit\" or press <CTRL+D>\n");
    fmt::print("Press <CTRL+C> to discard the current line\n");

    auto io = std::make_shared<cmdly::StandardIO>();
    auto history = std::make_shared<cmdly::MemoryHistory>();
    auto completion = std::make_shared<cmdly::Completion>();
    auto terminal = std::make_unique<cmdly::Terminal>(io, history, completion);

    terminal->setPromptStyle(cmdly::TextStyle(cmdly::Color::Green));
    terminal->setLineStyle(cmdly::TextStyle(cmdly::Color::Blue));
    terminal->setCursorStyle(cmdly::CursorStyle(cmdly::RgbColor::Red));

    terminal->onKeyPressed(
        cmdly::Key::Ctrl('h'), [](const cmdly::Key &, cmdly::Line &line, cmdly::Cursor &cursor, cmdly::Terminal &terminal) {
            // Erase the current input line, otherwise the message printed
            // below would leave a stale copy of the line behind.
            terminal.writeText("\r\033[K");
            terminal.writeText("hello!\n", cmdly::TextStyle(cmdly::Color::Red));
            line.update();
            // Printing the message moved the terminal cursor to another row,
            // so the cached cursor position has to be refreshed. Without this
            // the next keystroke would move the cursor back to the row the
            // message was printed from.
            cursor.sync();
            return cmdly::KeyPressed::Status::CONTINUE;
        });

    // By default both <CTRL+C> and <CTRL+D> quit the terminal (see
    // Terminal::registerDefaultKeyListeners). Drop the default <CTRL+C>
    // binding and replace it with a handler that only discards the current
    // line: it clears the input, redraws the prompt and keeps reading. The
    // <CTRL+D> binding is left untouched, so it still quits the program.
    terminal->removeKeyPressed(cmdly::Key::Ctrl('c'));
    terminal->onKeyPressed(
        cmdly::Key::Ctrl('c'), [](const cmdly::Key &, cmdly::Line &line, cmdly::Cursor &cursor, cmdly::Terminal &) {
            line.setContent("");
            line.update();
            cursor.moveToHome();
            return cmdly::KeyPressed::Status::CONTINUE;
        });

    terminal->onLineEntered([](const std::string &line, cmdly::Terminal &terminal) {
        if (line == "help") {
            terminal.writeText("Allowed commands:\n");
            terminal.writeText("  help - show this help\n");
            terminal.writeText("  echo - echo intput\n");
            terminal.writeText("  exit - quit terminal\n");
            return cmdly::LineEntered::Status::CONTINUE;
        }
        return cmdly::LineEntered::Status::OK;
    });
    completion->insert("help");

    terminal->onLineEntered([](const std::string &line, cmdly::Terminal &terminal) {

#ifdef __cpp_lib_starts_ends_with
        if (line.starts_with("echo")) {
#else
        if (!line.compare(0, 4, "echo")) {
#endif
            if (line.size() > 4)
                terminal.writeText(line.substr(5) + "\n");
            else
                terminal.writeText("\n");
            return cmdly::LineEntered::Status::CONTINUE;
        }
        return cmdly::LineEntered::Status::OK;
    });
    completion->insert("echo");

    terminal->onLineChanged([](const std::string &content, cmdly::Line &line, cmdly::Cursor &, cmdly::Terminal &) {
        if (content == "red") {
            line.setContentStyle(cmdly::TextStyle(cmdly::Color::Red));
            line.update();
        } else if (content == "blue") {
            line.setContentStyle(cmdly::TextStyle(cmdly::Color::Blue));
            line.update();
        } else if (content == "green") {
            line.setContentStyle(cmdly::TextStyle(cmdly::Color::Green));
            line.update();
        }
        return cmdly::LineChanged::Status::OK;
    });

    terminal->run("console> ");
    terminal->resetStyle();

    return 0;
}
```

### 自定义 <CTRL+C> 与 <CTRL+D>

默认情况下，`Terminal` 的构造函数会注册 <CTRL+C> 和 <CTRL+D> 两个按键监听器，它们都会让程序退出（见 `Terminal::registerDefaultKeyListeners`）。

由于 `onKeyPressed()` 会把新的监听器追加到对应按键的监听器列表末尾，而 `handleKeyPressed()` 会在遇到第一个返回非 `OK` 状态的监听器时立即停止，因此默认监听器会“抢先”执行，之后注册的监听器不会生效。要覆盖默认行为，必须先用 `removeKeyPressed()` 清除该按键的默认绑定，再注册自己的处理函数。

上面的高级示例正是这样做的：

- <CTRL+C> 只丢弃当前正在输入的行：清空输入内容、重绘提示符、把光标移回提示符末尾，然后继续读取，程序不会退出。
- <CTRL+D> 保持默认行为不变，仍然用于退出程序。

### 在编辑过程中打印输出时保持光标正确

`Cursor` 会缓存自身的位置，并在每次移动时以绝对坐标写入终端（`\033[行;列H`）。如果应用程序在行被编辑期间打印了带有换行的内容（例如上面的 <CTRL+H> 处理函数），终端的真正光标就会移动到另一行，而缓存中的行号随即失效。此时下一次按键会把光标“拽回”到旧行号上，看起来就像光标莫名其妙地跳回了刚才打印消息的位置。

解决办法是在打印完消息后调用 `Cursor::sync()`：

```cpp
terminal.writeText("hello!\n", cmdly::TextStyle(cmdly::Color::Red));
line.update();
cursor.sync();
```

`sync()` 会重新向终端查询真实位置并采用其中的行号，同时保留行内逻辑列号（因此用户在打印前移动过的光标位置不会丢失），最后把终端光标重新移动到该位置。

## 许可证

本项目基于 [Apache License, Version 2.0](LICENSE) 授权。

本项目是 [lpodkalicki/cmdly](https://github.com/lpodkalicki/cmdly) 的一个分支（fork）。
原始代码的部分内容仍以 BSD 3-Clause 许可证授权
（见 [LICENSE-BSD](LICENSE-BSD)），Copyright (c) 2023, Łukasz Podkalicki。

# Cmdly

<p align="center">
  <a href="README.md">English</a> · 中文
</p>

Cmdly 是一个用于构建交互式命令行编辑器的 C++ 库，类似 bash 的 readline 或 zsh 的 zle。它支持 POSIX 终端（Linux、macOS 及类似系统），同时也能从管道和重定向文件中读取命令。该库以 C++23 模块的形式分发，并使用 [mcpp](https://github.com/mcpp-community/mcpp) 进行构建。

当前版本：**2.0.0**。各版本变更见 [CHANGELOG.md](CHANGELOG.md)。

- `Commercial-Ready`：Cmdly 是开源软件，可在商业项目中免费使用，因此非常适合个人及企业级应用。

- `Easy Integration`：与现有项目的集成十分简单：只需在 C++23 模块项目中导入 `skl.cmdly` 模块，并将 `cmdly.cmdly` 添加为依赖项即可。

- `Simple API`：Cmdly 提供扎实的 API，帮助开发者轻松创建和定制界面，而命令的解析与执行仍由宿主应用（host application）负责。

## 功能特性

- 交互式行编辑，支持光标导航、单词操作与 Emacs 风格快捷键。
- 支持 UTF-8 输入与按显示宽度渲染，可正确处理常见的组合字符与 emoji 序列。
- 命令历史可存于内存或文件，支持增量式反向搜索（`Ctrl+R`）。
- 基于命令历史提供内联自动建议，用 `Right` 或 `End` 接受。
- 实时 Python/Bash 风格语法高亮，可用回调替换高亮逻辑。
- 支持 `Tab` 命令名补全，以及可选的上下文感知参数补全。
- 支持 bracketed paste（括号粘贴）单行化，并可配置输入长度上限。
- 可配置提示符、输入文本与光标样式。
- 支持 key-pressed、line-changed 与 line-entered 回调。
- 自动处理非交互式输入，不进入 raw 模式、不输出 ANSI 提示符，也不做终端编辑。
- 通过显式读行结果区分已接受、被中断与 EOF，并以 `std::expected` 返回。

## 环境要求

|          |                                                                                                            |
| -------- | ---------------------------------------------------------------------------------------------------------- |
| C++ 标准 | 带模块功能的 C++23                                                                                         |
| 包管理器 | [mcpp](https://github.com/mcpp-community/mcpp)（通过 [xlings](https://github.com/openxlings/xlings) 安装） |
| 编译器   | mcpp 工具链（支持 GCC 14+ 或 Clang 18+ 的模块功能）                                                        |
| 平台     | Linux、macOS 及其他 POSIX 系统；Windows 10 (1607) 或更新版本                                               |

在 Windows 上，`StandardIO` 通过 Win32 API 与 console 交互，并把 console 切换到等价的 raw 模式，因此需要 Windows 10 (1607) 或更新版本才能完整工作。Windows Terminal 以及较新的 `conhost` 支持本库依赖的虚拟终端序列（颜色、光标控制、按键读取）。

## 目录结构

该仓库是一个虚拟 mcpp 工作区（workspace）：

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

## 依赖

| 包名                                                        | 版本     | 是否必需   | 用途     |
| ----------------------------------------------------------- | -------- | ---------- | -------- |
| [`mcpplibs.mtest`](https://github.com/mcpp-community/mtest) | `0.11.3` | 仅用于测试 | 测试用例 |

格式化使用 C++23 标准库（`std::format`、`std::print`），因此没有运行时依赖；`mcpplibs.mtest` 由 mcpp 为 `mcpp test` 解析，不涉及 CMake、vcpkg 或系统包步骤。

## 构建

```sh
git clone https://github.com/Sukanle/cmdly.git
cd cmdly

mcpp build          # the workspace: library and examples
mcpp test           # the test suite
```

若只需构建库：

```sh
mcpp build -p cmdly.cmdly
```

运行示例程序：

```sh
mcpp run -p cmdly-examples basic          # or: advanced, stdio-reader
```

在 Linux 主机上可以直接交叉编译 Windows 目标：

```sh
mcpp build --target x86_64-windows-gnu --toolchain llvm@23.1.3
```

也可以用 Zig 对 Windows 分支做类型检查（不需要 Windows SDK）：

```sh
./scripts/check-windows-cross.sh
```

## 使用模块

将该包添加到 mcpp 项目中：

```toml
[dependencies]
cmdly.cmdly = { path = "path/to/cmdly/packages/cmdly" }
```

然后导入 umbrella 模块，或单个分区：

```cpp
import skl.cmdly;          // everything
// import skl.cmdly:key;   // only the partition you need
```

所有类型均位于 `skl::cmdly` 命名空间中。

### 按键读取示例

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

### 基本终端示例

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

### 高级示例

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

完整的程序代码存放在 `packages/examples/` 中。

## 键盘快捷键

| 快捷键                      | 操作                                   |
| --------------------------- | -------------------------------------- |
| `Left` / `Right`            | 移动一个字符簇                         |
| `Home` / `End`              | 移动到行首 / 行尾                      |
| `Ctrl+A` / `Ctrl+E`         | 移动到行首 / 行尾                      |
| `Ctrl+B` / `Ctrl+F`         | 向后 / 向前移动一个字符簇              |
| `Alt+B` / `Alt+F`           | 向后 / 向前移动一个单词                |
| `Backspace` / `Delete`      | 删除前一个 / 后一个字符簇              |
| `Ctrl+W`                    | 删除前一个单词                         |
| `Alt+D`                     | 删除后一个单词                         |
| `Ctrl+U` / `Ctrl+K`         | 从光标位置删除到行首 / 行尾            |
| `Ctrl+Y`                    | yank（取回）最近 kill 的文本           |
| `Ctrl+L`                    | 清空屏幕并重新绘制输入行               |
| `Up` / `Down`               | 浏览命令历史记录                       |
| `Ctrl+R`                    | 增量式反向搜索历史记录                 |
| `Right` / `End`（位于行尾） | 接受当前显示的历史记录建议             |
| `Tab`                       | 补全命令名称                           |
| `Enter`                     | 接受当前输入的行内容                   |
| `Ctrl+C`                    | 取消当前输入的行，且不将其加入历史记录 |
| `Ctrl+D`                    | 空行时表示 EOF；否则删除下一个字符     |

连续的 kill 命令会把删除的文本累积起来，供 `Ctrl+Y` 取回。单词导航将 ASCII 字母、数字、下划线以及非 ASCII 字符视为单词字符，而标点符号则用作分隔符。

### 历史记录搜索

按下 `Ctrl+R` 并输入子字符串，即可从最新的历史记录项开始向更早的项进行搜索。再次按下 `Ctrl+R` 可查找下一个匹配项，按下 `Backspace` 可更改查询条件。`Enter` 接受当前匹配项；方向键也可接受它并继续编辑。按下 `Esc` 或 `Ctrl+G` 可取消搜索并恢复未完成的输入行。按下 `Ctrl+C` 可中断整个输入行。

### 内联自动建议

当光标位于非空行的末尾时，Cmdly 会查找以已输入文本开头的最新历史记录项。剩余的后缀会以浅色字体显示，且不会改变输入缓冲区的内容。按下 `Right` 或 `End` 即可接受整个后缀；按下 `Enter` 则仅处理实际输入的文本。当光标移入该行或开始进行历史记录反向搜索时，这些建议会消失。

自动建议默认处于开启状态。如需关闭，可使用 `terminal.setAutosuggestionsEnabled(false)`。

### 语法高亮

语法高亮默认是关闭的。可选择内置的 Python 风格或 Bash 风格分词器，或自行提供回调：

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

内置分词器（tokenizer）会为标识符、作用域限定名、数字、带引号的字符串、后跟 `(` 的函数名，以及以 `#` 开头的注释着色。它们是轻量级分词器，并非 Python 或 Bash 解析器；不校验表达式，也不执行命令。

每个 `HighlightSpan` 都基于未修改的 UTF-8 输入中的字节偏移量来工作。这些范围必须有序、不重叠，并与 UTF-8 字素簇（grapheme cluster）边界对齐。渲染器会忽略无效的范围。语法高亮仅影响显示，历史记录、光标位置、自动建议以及已提交的命令文本均保持不变。

## 补全与回调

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

内置的静态 provider 只包含命令名，不含参数值：`sta<Tab>` 可能完成为 `status `，但在 `status ` 之后按 `Tab` 不会再提示命令名。`Context` 提供完整 `line`、按字节计的 `cursor`、`token_start`、`token_end`，以及光标前的 token `prefix`；参数处理器的候选会按前缀过滤，并且只替换当前 token。

## 持久化历史记录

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

`FileHistory::load()` 允许文件在首次使用时缺失。`load()` 与 `save()` 通过 `std::expected<void, skl::cmdly::IOError>` 报告错误，不再抛出异常；错误同时提供 `what()` 与 `std::error_code`。`save()` 会在同一目录下创建临时文件并一步替换目标文件（POSIX 用 `mkstemp`/`rename`，Windows 用 `GetTempFileNameW`/`MoveFileExW`），因此写入失败不会截断已有历史。

## 管道与重定向输入

Cmdly 会检测输入和输出是否来自终端。对于非交互式数据流，它会以换行符分隔的方式读取命令，且不会启用原始模式，也不会输出提示符或 ANSI 编辑序列。最后一行即使没有尾随换行符也会被接受。

```sh
printf 'help\nexit\n' | ./build/examples/advanced_terminal
./build/examples/advanced_terminal < commands.txt
```

仅在 `io->isInteractive()` 为真时打印横幅。

## 输入与终端相关说明

- `StandardIO` 使用 POSIX `termios`、`poll` 以及终端转义序列来实现交互式编辑功能；在 Windows 上则改为通过 Win32 API 驱动 console。
- 渲染器从不向终端查询光标位置；它跟踪已绘制的行并做相对移动，因此不响应 DSR 的终端也能正常工作。
- bracketed paste 会被规范化为单行。默认最大粘贴量为 1 MiB，超出即丢弃。
- 字素簇处理覆盖常见终端场景，但并非 Unicode 字素分割（UAX #29）的完整实现。不同终端模拟器的渲染可能存在差异。
- `Ctrl+C` 会取消 raw 模式下的当前编辑，但不会自动终止应用。空行时或流到达 EOF 时，`Ctrl+D` 结束 `terminal.run()`。
- 失败通过 `std::expected` 报告：`readLine()`、`run()` 以及历史记录的加载/保存都不抛异常。只有底层传输（`IO::write()`，以及经它绘制的 `Terminal` 辅助方法如 `writeText()`）仍会抛出 `IOError`，因为写入失败会中止正在进行的绘制。

## 模块分区

| 分区                      | 内容                                                                           |
| ------------------------- | ------------------------------------------------------------------------------ |
| `skl.cmdly:exception`     | `CmdlyError`、`IOError`、`CursorError`，以及 `std::error_code`                 |
| `skl.cmdly:formatter`     | 用于 `std::format` 的 `StringLikeFormatter`                                    |
| `skl.cmdly:utf8`          | UTF-8 解码以及字符簇与显示宽度相关的辅助函数                                   |
| `skl.cmdly:key`           | `Key` 以及内置的键常量                                                         |
| `skl.cmdly:key_decoder`   | `KeyDecoder`（转义序列、UTF-8、带括号的粘贴内容）                              |
| `skl.cmdly:style`         | `Color`、`RgbColor`、`TextStyle`、`CursorStyle`                                |
| `skl.cmdly:highlighter`   | `HighlightSpan`、`Highlighter`、`highlighters::none/python/bash`               |
| `skl.cmdly:io`            | `IO`、`StandardIO`、`DummyIO`, `Size`                                          |
| `skl.cmdly:line_renderer` | `LineRenderer`                                                                 |
| `skl.cmdly:line`          | `Line`                                                                         |
| `skl.cmdly:cursor`        | `Cursor`                                                                       |
| `skl.cmdly:listener`      | `Listener`、`KeyPressedListener`、`LineChangedListener`、`LineEnteredListener` |
| `skl.cmdly:history`       | `History`、`MemoryHistory`、`FileHistory`                                      |
| `skl.cmdly:completion`    | `Completion`                                                                   |
| `skl.cmdly:terminal`      | `Terminal`, `ReadLineResult`                                                   |

## 许可证

本项目遵循 [Apache License, Version 2.0](LICENSE) 的许可协议。

该项目是 [lpodkalicki/cmdly](https://github.com/lpodkalicki/cmdly) 的分支版本。原始代码中的部分内容仍受 BSD 3-Clause License 的约束（详见 [LICENSE-BSD](LICENSE-BSD)），版权所有 © 2023，Łukasz Podkalicki。

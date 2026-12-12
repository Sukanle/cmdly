# Changelog

All notable changes to this fork of cmdly are documented here. The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.0.1] - 2026-12-13

### Fixed

- Listener callbacks and the line suggestion provider use `std::function` instead of `std::move_only_function`: libc++ (LLVM 22, the toolchain the package index builds with on its Linux/LLVM shard) does not implement P0288 yet, so the module did not compile there.

## [2.0.0] - 2026-12-13

The release that turns the fork into a C++23 module package built with mcpp.

### Added

- `std::expected` results for `Terminal::readLine()`, `readLineWithStatus()`, `run()` and `History::load()` / `save()`; failures carry an `IOError` with a `std::error_code` and a message.
- `IO::print()` for `std::format`-style output, and `IO::Size` returned by `getWindowSize()` instead of two out-parameters.
- `Key::Insert` and `Key::Menu`, decoded from `ESC [ 2 ~` and `ESC [ 29 ~`.
- A lookup table in `KeyDecoder::complete()` replaces the chain of sequence comparisons.
- `scripts/check-windows-cross.sh` type-checks the Windows branches with `zig c++ -target x86_64-windows-gnu` on a Linux host.
- CI builds and tests natively on Linux and Windows with mcpp (manual workflow dispatch).
- UTF-8 helpers, key decoder, line renderer, highlighter and string helpers as separate module partitions.
- Windows console backend in `StandardIO` (Win32 raw mode, `ReadFile` / `WriteFile`, window size via the console API).

### Changed

- The library is a C++23 module, `skl.cmdly`, with one partition per component; all types live in `skl::cmdly`. Implementation units moved to `src/`.
- Formatting uses the C++23 standard library (`std::format`, `std::println`, `std::formatter`); the `fmt` dependency is gone.
- `History::find()` uses `std::string::contains`, `Completion` filters with `std::views::filter` and `std::ranges::to`, `FontStyle` uses `std::to_underlying`.
- Class member variables use a leading underscore (`_code`, `_data`, ...).
- Listener callbacks use `std::move_only_function`.
- The `string` partition is internal to the module and no longer exported.

### Removed

- CMake build files, GoogleTest/GoogleMock and the `fmt` dependency.
- `IO::getCursorPosition()`: the renderer tracks the rows it drew and moves relatively, so terminals that do not answer DSR queries need no fallback.

### Fixed

- `Ctrl+C` cancels the current line without leaving the application; `Ctrl+D` signals end of input.
- File history saves atomically on every platform: `mkstemp` + `fsync` + `rename` on POSIX, `GetTempFileNameW` + `FlushFileBuffers` + `MoveFileExW` on Windows. A failed write never truncates existing history.
- Bracketed paste is limited to 1 MiB and sanitized to a single line.
- Unicode rendering handles combining characters, emoji clusters and wrapped lines, and redraws after a terminal resize.
- The Windows path of `StandardIO` compiles again: its platform helpers are member functions of the class (a Zig cross-compile for `x86_64-windows-gnu` found the broken free functions).

## [1.1.0] - 2026-11-07

Merged upstream lpodkalicki/cmdly 1.1.

### Added

- UTF-8 input and width-aware rendering.
- Incremental reverse history search (`Ctrl+R`).
- Inline history autosuggestions.
- Context-aware argument completion.
- Python-like and Bash-like syntax highlighting.
- Emacs-style key bindings.
- Bracketed paste with a size limit.
- Non-interactive input streams.

## [1.0.0] - 2026-10-12

Initial fork: Apache-2.0 licensing for new code, C++11 cleanup, cursor-position fallback for terminals that cannot report it, and the first module packaging.

[2.0.1]: https://github.com/Sukanle/cmdly/compare/v2.0.0...v2.0.1
[2.0.0]: https://github.com/Sukanle/cmdly/compare/v1.1.0...v2.0.0
[1.1.0]: https://github.com/Sukanle/cmdly/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/Sukanle/cmdly/releases/tag/v1.0.0

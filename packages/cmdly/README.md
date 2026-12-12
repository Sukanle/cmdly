# cmdly.cmdly

The cmdly line editor as one C++23 module, `skl.cmdly`.

```toml
[dependencies]
cmdly.cmdly = { path = "packages/cmdly" }
```

```cpp
import skl.cmdly;
```

The umbrella module re-exports every partition:

| Partition                 | Contents                                                                       |
| ------------------------- | ------------------------------------------------------------------------------ |
| `skl.cmdly:exception`     | `CmdlyError`, `IOError`, `CursorError`                                         |
| `skl.cmdly:formatter`     | `StringLikeFormatter` for `std::format`                                        |
| `skl.cmdly:utf8`          | UTF-8 decoding, cluster and display-width helpers                              |
| `skl.cmdly:key`           | `Key` and the built-in key constants                                           |
| `skl.cmdly:key_decoder`   | `KeyDecoder` (escape sequences, UTF-8, bracketed paste)                        |
| `skl.cmdly:style`         | `Color`, `RgbColor`, `TextStyle`, `CursorStyle`                                |
| `skl.cmdly:highlighter`   | `HighlightSpan`, `Highlighter`, `highlighters::none/python/bash`               |
| `skl.cmdly:io`            | `IO`, `StandardIO`, `DummyIO`                                                  |
| `skl.cmdly:line_renderer` | `LineRenderer`                                                                 |
| `skl.cmdly:line`          | `Line`                                                                         |
| `skl.cmdly:cursor`        | `Cursor`                                                                       |
| `skl.cmdly:listener`      | `Listener`, `KeyPressedListener`, `LineChangedListener`, `LineEnteredListener` |
| `skl.cmdly:history`       | `History`, `MemoryHistory`, `FileHistory`                                      |
| `skl.cmdly:completion`    | `Completion`                                                                   |
| `skl.cmdly:terminal`      | `Terminal`                                                                     |

`modules/` holds the interfaces and `src/` the implementation units of module `skl.cmdly`; the test suite is the separate workspace member `cmdly.tests`.

## Error policy

`skl.cmdly:io` documents the full policy; the short version:

| Situation                               | Signalling                                          |
| --------------------------------------- | --------------------------------------------------- |
| EOF or failed `read(2)` in `getKey()`   | `Key::EndOfFile`                                    |
| EOF or failed `read(2)` in `getChar()`  | `static_cast<char>(-1)`                             |
| `write(2)` fails                        | `IOError` carrying the `errno` in `std::error_code` |
| window size unavailable                 | implementation fallback (`StandardIO`: 160x24)      |
| history file cannot be read or replaced | `std::expected` with an `IOError`                   |
| a line cannot be read or written        | `std::expected` with an `IOError`                   |

`Terminal::readLine()`, `readLineWithStatus()`, `run()` and `FileHistory::load()` / `save()` do not throw: they return `std::expected<T, IOError>`. `KeyDecoder::nextKey()` returns `std::optional<Key>`, so the decoder has no error path either.

The only exceptions left are transport failures, all raised from `src/io.cpp` and `IO::write()`, and they are caught at the terminal boundary listed above:

- `getKey()` / `getChar()`: `poll` or `read` failure while reading input.
- `beginSession()`: the terminal attributes or console mode cannot be read or applied.
- `write()`: `write(2)` / `WriteFile` fails; `Terminal::writeText()`, `bell()`, `clearCurrentLine()` and `setCursorStyle()` propagate it while drawing.

Removing these would mean threading an error value through `IO::write`, `LineRenderer` and every `Line`/`Cursor` method that listeners call. The gain does not justify the noise: a write failure aborts the current redraw anyway, and the public entry points already convert it to `std::expected`.

The renderer never queries the cursor position, so a terminal that does not answer DSR queries still works: `LineRenderer` tracks the rows it drew and moves relatively.

`IOError` derives from `CmdlyError`, which exposes both `std::error_code code()` and `what()`: `code()` is machine-readable, `what()` is for logs and terminal output.

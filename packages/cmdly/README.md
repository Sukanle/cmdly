# cmdly.cmdly

The cmdly line editor as one C++23 module, `cmdly`.

```toml
[dependencies]
cmdly.cmdly = { path = "packages/cmdly" }
```

```cpp
import cmdly;
```

The umbrella module re-exports every partition:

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

`modules/` holds the interfaces, `src/` the implementation units of module
`cmdly`, and `tests/` the `mcpplibs.mtest` cases.

## Error policy

`cmdly:io` documents the full policy; the short version:

| Situation | Signalling |
|---|---|
| EOF or failed `read(2)` in `getKey()` | `Key::Ctrl('d')` (EOF sentinel) |
| EOF or failed `read(2)` in `getChar()` | `-1` |
| terminal cannot report the cursor position | `getCursorPosition()` returns `false`; `Cursor` falls back to relative motion |
| terminal reports an invalid 0-based cursor position | `CursorError` with `std::errc::protocol_error` |
| `write(2)` fails | `IOError` carrying the `errno` in `std::error_code` |
| window size unavailable | implementation fallback (`StandardIO`: 160x24) |

All `cmdly` exceptions derive from `CmdlyError`, which exposes both
`std::error_code code()` and `what()`: `code()` is machine-readable, `what()`
is for logs and terminal output. Handle the exceptions at the application
boundary, for example around `Terminal::readLine()`.

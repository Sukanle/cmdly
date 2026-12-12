#!/usr/bin/env python3
"""Flatten the cmdly module partitions into plain headers for a cross-check.

This is not a build system. It exists so a foreign compiler (for example
`zig c++ -target x86_64-windows-gnu`) can type-check the platform-specific
code that the Linux module build never instantiates.

The generated tree mirrors the module graph: one `cm_<partition>.h` per
interface, an `all.h` that includes them in dependency order, one `.cpp` per
implementation unit, and a `tu.cpp` that includes the whole interface.

    python3 scripts/flatten_modules.py --out /tmp/cmdly-flat
"""

from __future__ import annotations

import argparse
import pathlib
import re

STD_INCLUDES = """#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <exception>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <print>
#include <ranges>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
"""


def strip_export_block(text: str) -> str:
    """Remove `export { ... }` wrappers, keeping the declarations."""
    out: list[str] = []
    index = 0
    while True:
        start = text.find("export {", index)
        if start == -1:
            out.append(text[index:])
            break
        out.append(text[index:start])
        depth = 0
        cursor = start + len("export {")
        while cursor < len(text):
            char = text[cursor]
            if char == "{":
                depth += 1
            elif char == "}":
                if depth == 0:
                    cursor += 1
                    break
                depth -= 1
            cursor += 1
        out.append(text[start + len("export {") : cursor - 1])
        index = cursor
    return "".join(out)


def transform(text: str) -> str:
    text = strip_export_block(text)
    lines: list[str] = []
    for line in text.splitlines():
        stripped = line.strip()
        if re.fullmatch(r"(export )?module( skl\.cmdly(:\w+)?)?;", stripped):
            continue
        if stripped == "import std.compat;":
            lines.append('#include "std_compat.h"')
            continue
        match = re.fullmatch(r"(?:export )?import :(\w+);", stripped)
        if match:
            lines.append(f'#include "cm_{match.group(1)}.h"')
            continue
        lines.append(line.replace("export namespace ", "namespace "))
    return "\n".join(lines) + "\n"


def dependencies(text: str) -> list[str]:
    return re.findall(r"^\s*(?:export\s+)?import\s+:(\w+);", text, flags=re.MULTILINE)


def order(modules: dict[str, str]) -> list[str]:
    ordered: list[str] = []
    state: dict[str, int] = {}

    def visit(name: str, trail: tuple[str, ...]) -> None:
        if state.get(name) == 2:
            return
        if state.get(name) == 1:
            raise SystemExit(f"import cycle: {' -> '.join((*trail, name))}")
        state[name] = 1
        for dependency in dependencies(modules[name]):
            if dependency in modules:
                visit(dependency, (*trail, name))
        state[name] = 2
        ordered.append(name)

    for name in modules:
        visit(name, ())
    return ordered


def main() -> int:
    parser = argparse.ArgumentParser(description="Flatten the cmdly module partitions")
    parser.add_argument(
        "--root",
        type=pathlib.Path,
        default=pathlib.Path(__file__).resolve().parent.parent / "packages" / "cmdly",
    )
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()

    root: pathlib.Path = args.root
    out: pathlib.Path = args.out
    out.mkdir(parents=True, exist_ok=True)

    modules = {
        path.stem: path.read_text(encoding="utf-8")
        for path in sorted((root / "modules").glob("*.cppm"))
    }
    if not modules:
        raise SystemExit(f"no module partitions under {root / 'modules'}")

    (out / "std_compat.h").write_text(STD_INCLUDES, encoding="utf-8")

    for name, text in modules.items():
        (out / f"cm_{name}.h").write_text(
            "#pragma once\n" + transform(text), encoding="utf-8"
        )

    names = order(modules)
    (out / "all.h").write_text(
        "#pragma once\n" + "".join(f'#include "cm_{name}.h"\n' for name in names),
        encoding="utf-8",
    )

    sources = sorted((root / "src").glob("*.cpp"))
    for source in sources:
        body = transform(source.read_text(encoding="utf-8"))
        if '"all.h"' not in body:
            body = '#include "all.h"\n' + body
        (out / source.name).write_text(body, encoding="utf-8")

    (out / "tu.cpp").write_text('#include "all.h"\n', encoding="utf-8")
    print(f"flattened {len(modules)} partitions and {len(sources)} sources into {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

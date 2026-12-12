/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace skl::cmdly {

Key Key::Any = Key(-1);
Key Key::Tab = Key(9);
Key Key::Enter = Key(13);
Key Key::Esc = Key(27);
Key Key::EndOfFile = Key("EOF");
Key Key::Backspace = Key(127);
Key Key::ArrowUp = Key("^[A");
Key Key::ArrowDown = Key("^[B");
Key Key::ArrowRight = Key("^[C");
Key Key::ArrowLeft = Key("^[D");
Key Key::End = Key("^[F");
Key Key::Home = Key("^[H");
Key Key::F1 = Key("^OP");
Key Key::F2 = Key("^OQ");
Key Key::F3 = Key("^OR");
Key Key::F4 = Key("^OS");
Key Key::F5 = Key("^[15~");
Key Key::F6 = Key("^[17~");
Key Key::F7 = Key("^[18~");
Key Key::F8 = Key("^[19~");
Key Key::F9 = Key("^[20~");
Key Key::F10 = Key("^[21~");
Key Key::F11 = Key("^[23~");
Key Key::F12 = Key("^[24~");
Key Key::Insert = Key("^[2~");
Key Key::Menu = Key("^[29~");
Key Key::Delete = Key("^[3~");
Key Key::PageUp = Key("^[5~");
Key Key::PageDown = Key("^[6~");

RgbColor RgbColor::Default = RgbColor();
RgbColor RgbColor::Black = RgbColor(0, 0, 0);
RgbColor RgbColor::Red = RgbColor(205, 0, 0);
RgbColor RgbColor::Green = RgbColor(0, 205, 0);
RgbColor RgbColor::Yellow = RgbColor(205, 205, 0);
RgbColor RgbColor::Blue = RgbColor(0, 111, 184);
RgbColor RgbColor::Magenta = RgbColor(205, 0, 205);
RgbColor RgbColor::Cyan = RgbColor(0, 205, 205);
RgbColor RgbColor::White = RgbColor(229, 229, 229);

Color Color::Default = Color();
Color Color::Black = Color(0);
Color Color::Red = Color(1);
Color Color::Green = Color(2);
Color Color::Yellow = Color(3);
Color Color::Blue = Color(4);
Color Color::Magenta = Color(5);
Color Color::Cyan = Color(6);
Color Color::White = Color(7);

TextStyle TextStyle::Default = TextStyle();

CursorStyle CursorStyle::Default = CursorStyle();

} /* End of namespace skl::cmdly */

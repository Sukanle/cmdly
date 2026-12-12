/*
 * Copyright (c) 2023 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace skl::cmdly {

Key Key::Any = Key(static_cast<char>(-1));
Key Key::Tab = Key(9);
Key Key::Enter = Key(13);
Key Key::Esc = Key(27);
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

} /* End of namespace cmdly */

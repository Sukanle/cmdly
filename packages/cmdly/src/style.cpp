/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace skl::cmdly {

RgbColor::RgbColor()
    : red(0)
    , green(0)
    , blue(0)
    , is_default(true) {}

RgbColor::RgbColor(const uint8_t red_, const uint8_t green_, const uint8_t blue_)
    : red(red_)
    , green(green_)
    , blue(blue_)
    , is_default(false) {}

bool RgbColor::operator==(const RgbColor &color) const {
    return red == color.red && green == color.green && blue == color.blue && is_default == color.is_default;
}

bool RgbColor::operator!=(const RgbColor &color) const { return !(*this == color); }

Color::Color()
    : code(0)
    , is_default(true) {}

Color::Color(const uint8_t code_)
    : code(code_)
    , is_default(false) {}

bool Color::operator==(const Color &color) const { return code == color.code && is_default == color.is_default; }

bool Color::operator!=(const Color &color) const { return !(*this == color); }

uint16_t operator&(const FontStyle &s1, const FontStyle &s2) { return std::to_underlying(s1) & std::to_underlying(s2); }

FontStyle operator|(const FontStyle &s1, const FontStyle &s2) {
    return static_cast<FontStyle>(std::to_underlying(s1) | std::to_underlying(s2));
}

std::string ColorConverter::fontStyleToCodeSequence(const FontStyle &font_style) {
    std::string sequence;
    for (int i = 1; i < FONT_STYLE_NUM; ++i) {
        if (std::to_underlying(font_style) & (1 << i)) std::format_to(std::back_inserter(sequence), "\033[{}m", i);
    }
    return sequence;
}

std::string ColorConverter::cursorRgbColorToCodeSequence(const RgbColor &color) {
    if (color.is_default) return "\033]112\007";
    return std::format("\033]12;#{:02x}{:02x}{:02x}\033\\", color.red, color.green, color.blue);
}

std::string ColorConverter::foregroundTextColorToCodeSequence(const Color &color) {
    return colorToCodeSequence(color, 38);
}

std::string ColorConverter::backgroundTextColorToCodeSequence(const Color &color) {
    return colorToCodeSequence(color, 48);
}

std::string ColorConverter::colorToCodeSequence(const Color &color, const uint32_t code) {
    if (color.is_default) return "";
    return std::format("\033[{};5;{}m", code, static_cast<int>(color.code));
}

std::string ColorConverter::rgbColorToCodeSequence(const RgbColor &color, const uint32_t code) {
    if (color.is_default) return "";
    return std::format("\033[{};2;{};{};{}m", code, static_cast<int>(color.red), static_cast<int>(color.green),
        static_cast<int>(color.blue));
}

TextStyle::TextStyle(const Color foreground_color, const Color background_color, const FontStyle font_style)
    : _foreground_color(foreground_color)
    , _background_color(background_color)
    , _font_style(font_style) {
    _code_sequence = convertToCodeSequence();
}

std::string TextStyle::str() const { return _code_sequence; }

bool TextStyle::operator==(const TextStyle &text_style) const { return _code_sequence == text_style._code_sequence; }

bool TextStyle::operator!=(const TextStyle &text_style) const { return !(*this == text_style); }

std::string TextStyle::convertToCodeSequence() const {
    if (_foreground_color == Color::Default
        && _background_color == Color::Default
        && _font_style == FontStyle::DEFAULT) {
        return "";
    }
    return ColorConverter::foregroundTextColorToCodeSequence(_foreground_color)
         + ColorConverter::backgroundTextColorToCodeSequence(_background_color)
         + ColorConverter::fontStyleToCodeSequence(_font_style);
}

CursorStyle::CursorStyle(const RgbColor &color)
    : _color(color) {
    if (_color == RgbColor::Default)
        _code_sequence = "\033]112\007";
    else
        _code_sequence = ColorConverter::cursorRgbColorToCodeSequence(color);
}

std::string CursorStyle::str() const { return _code_sequence; }

}   // namespace skl::cmdly

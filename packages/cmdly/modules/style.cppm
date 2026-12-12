/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:style;

import std.compat;
import :formatter;

export namespace skl::cmdly {

// RGB-color
struct RgbColor {
    static RgbColor Default;
    static RgbColor Black;
    static RgbColor Red;
    static RgbColor Green;
    static RgbColor Yellow;
    static RgbColor Blue;
    static RgbColor Magenta;
    static RgbColor Cyan;
    static RgbColor White;

    static constexpr std::string_view TERMINATOR = "\033[0m";

    uint8_t red;
    uint8_t green;
    uint8_t blue;
    bool is_default;

    explicit RgbColor();

    explicit RgbColor(uint8_t red_, uint8_t green_, uint8_t blue_);

    bool operator==(const RgbColor &color) const;

    bool operator!=(const RgbColor &color) const;
}; /* End of struct RgbColor */

// 256-color mode
struct Color {
    static Color Default;
    static Color Black;
    static Color Red;
    static Color Green;
    static Color Yellow;
    static Color Blue;
    static Color Magenta;
    static Color Cyan;
    static Color White;

    static constexpr std::string_view TERMINATOR = "\033[0m";

    uint8_t code;
    bool is_default;

    explicit Color();

    explicit Color(uint8_t code_);

    bool operator==(const Color &color) const;

    bool operator!=(const Color &color) const;
}; /* End of struct Color */

enum class FontStyle : uint16_t {
    DEFAULT = 0,
    NORMAL = 1,
    BOLD = 1 << 1,
    FAINT = 1 << 2,
    ITALIC = 1 << 3,
    UNDERLINE = 1 << 4,
    BLINK = 1 << 5,
    INVERT = 1 << 7,
    HIDE = 1 << 8,
    STRIKE = 1 << 9,
}; /* End of enum FontStyle */

constexpr uint8_t FONT_STYLE_NUM = 10;

[[nodiscard]] uint16_t operator&(const FontStyle &s1, const FontStyle &s2);

[[nodiscard]] FontStyle operator|(const FontStyle &s1, const FontStyle &s2);

class ColorConverter {
public:
    [[nodiscard]] static std::string fontStyleToCodeSequence(const FontStyle &font_style);

    [[nodiscard]] static std::string cursorRgbColorToCodeSequence(const RgbColor &color);

    [[nodiscard]] static std::string foregroundTextColorToCodeSequence(const Color &color);

    [[nodiscard]] static std::string backgroundTextColorToCodeSequence(const Color &color);

private:
    [[nodiscard]] static std::string colorToCodeSequence(const Color &color, uint32_t code);

    [[nodiscard]] static std::string rgbColorToCodeSequence(const RgbColor &color, uint32_t code);
};

class TextStyle {
public:
    static TextStyle Default;

    explicit TextStyle(Color foreground_color = Color::Default, Color background_color = Color::Default,
        FontStyle font_style = FontStyle::DEFAULT);

    [[nodiscard]] std::string str() const;

    bool operator==(const TextStyle &text_style) const;

    bool operator!=(const TextStyle &text_style) const;

private:
    Color _foreground_color;
    Color _background_color;
    FontStyle _font_style;
    std::string _code_sequence;

    [[nodiscard]] std::string convertToCodeSequence() const;
}; /* End of class TextStyle */

class CursorStyle {
public:
    static CursorStyle Default;

    explicit CursorStyle(const RgbColor &color = RgbColor::Default);

    [[nodiscard]] std::string str() const;

private:
    RgbColor _color;
    std::string _code_sequence;
}; /* End of class CursorStyle */

}   // namespace skl::cmdly

export {
    template<>
    struct std::formatter<skl::cmdly::CursorStyle, char> : skl::cmdly::StringLikeFormatter<skl::cmdly::CursorStyle> {};
    template<>
    struct std::formatter<skl::cmdly::TextStyle, char> : skl::cmdly::StringLikeFormatter<skl::cmdly::TextStyle> {};
}

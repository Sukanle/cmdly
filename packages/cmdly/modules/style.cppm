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

    std::uint8_t red;
    std::uint8_t green;
    std::uint8_t blue;
    bool is_default;

    explicit RgbColor()
        : red(0)
        , green(0)
        , blue(0)
        , is_default(true) {}

    explicit RgbColor(const std::uint8_t red_, const std::uint8_t green_, const std::uint8_t blue_)
        : red(red_)
        , green(green_)
        , blue(blue_)
        , is_default(false) {}

    bool operator==(const RgbColor &color) const {
        return red == color.red && green == color.green && blue == color.blue && is_default == color.is_default;
    }

    bool operator!=(const RgbColor &color) const { return !(*this == color); }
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

    std::uint8_t code;
    bool is_default;

    explicit Color()
        : code(0)
        , is_default(true) {}

    explicit Color(const std::uint8_t code_)
        : code(code_)
        , is_default(false) {}

    bool operator==(const Color &color) const { return code == color.code && is_default == color.is_default; }

    bool operator!=(const Color &color) const { return !(*this == color); }
}; /* End of struct Color */

enum class FontStyle : std::uint16_t {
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

constexpr std::uint8_t FONT_STYLE_NUM = 10;

inline std::uint16_t operator&(const FontStyle &s1, const FontStyle &s2) {
    return std::to_underlying(s1) & std::to_underlying(s2);
}

inline FontStyle operator|(const FontStyle &s1, const FontStyle &s2) {
    return static_cast<FontStyle>(std::to_underlying(s1) | std::to_underlying(s2));
}

class ColorConverter {
public:
    static std::string fontStyleToCodeSequence(const FontStyle &font_style) {
        std::string sequence;
        for (int i = 1; i < FONT_STYLE_NUM; ++i) {
            if (std::to_underlying(font_style) & (1 << i)) {
                std::format_to(std::back_inserter(sequence), "\033[{}m", i);
            }
        }
        return sequence;
    }

    static std::string cursorRgbColorToCodeSequence(const RgbColor &color) {
        if (color.is_default) {
            return "\033]112\007";
        }
        return std::format("\033]12;#{:02x}{:02x}{:02x}\033\\", color.red, color.green, color.blue);
    }

    static std::string foregroundTextColorToCodeSequence(const Color &color) { return colorToCodeSequence(color, 38); }

    static std::string backgroundTextColorToCodeSequence(const Color &color) { return colorToCodeSequence(color, 48); }

private:
    static std::string colorToCodeSequence(const Color &color, const std::uint32_t code) {
        if (color.is_default) {
            return "";
        }
        return std::format("\033[{};5;{}m", code, static_cast<int>(color.code));
    }

    static std::string rgbColorToCodeSequence(const RgbColor &color, const std::uint32_t code) {
        if (color.is_default) {
            return "";
        }
        return std::format("\033[{};2;{};{};{}m", code, static_cast<int>(color.red), static_cast<int>(color.green),
            static_cast<int>(color.blue));
    }
};

class TextStyle {
public:
    static TextStyle Default;

    explicit TextStyle(const Color foreground_color = Color::Default, const Color background_color = Color::Default,
        const FontStyle font_style = FontStyle::DEFAULT)
        : foreground_color_(foreground_color)
        , background_color_(background_color)
        , font_style_(font_style) {
        code_sequence_ = convertToCodeSequence();
    }

    [[nodiscard]] std::string str() const { return code_sequence_; }

    bool operator==(const TextStyle &text_style) const { return code_sequence_ == text_style.code_sequence_; }

    bool operator!=(const TextStyle &text_style) const { return !(*this == text_style); }

private:
    Color foreground_color_;
    Color background_color_;
    FontStyle font_style_;
    std::string code_sequence_;

    [[nodiscard]] std::string convertToCodeSequence() const {
        if (foreground_color_ == Color::Default
            && background_color_ == Color::Default
            && font_style_ == FontStyle::DEFAULT) {
            return "";
        }
        return ColorConverter::foregroundTextColorToCodeSequence(foreground_color_)
             + ColorConverter::backgroundTextColorToCodeSequence(background_color_)
             + ColorConverter::fontStyleToCodeSequence(font_style_);
    }
}; /* End of class TextStyle */

class CursorStyle {
public:
    static CursorStyle Default;

    explicit CursorStyle(const RgbColor &color = RgbColor::Default)
        : color_(color) {
        if (color_ == RgbColor::Default) {
            code_sequence_ = "\033]112\007";
        } else {
            code_sequence_ = ColorConverter::cursorRgbColorToCodeSequence(color);
        }
    }

    [[nodiscard]] std::string str() const { return code_sequence_; }

private:
    RgbColor color_;
    std::string code_sequence_;
}; /* End of class CursorStyle */

}   // namespace skl::cmdly

export {
    template<>
    struct std::formatter<skl::cmdly::CursorStyle, char> : skl::cmdly::StringLikeFormatter<skl::cmdly::CursorStyle> {};
    template<>
    struct std::formatter<skl::cmdly::TextStyle, char> : skl::cmdly::StringLikeFormatter<skl::cmdly::TextStyle> {};
}

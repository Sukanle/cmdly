module skl.cmdly;

import std.compat;

namespace {
bool isWordAt(const std::string &text, const size_t pos) {
    if (pos >= text.size()) {
        return false;
    }
    const auto c = static_cast<unsigned char>(text[pos]);
    return c >= 0x80 || isalnum(c) || c == '_';
}
}   // namespace

namespace skl::cmdly {

Cursor::Cursor(Line &line, const std::shared_ptr<IO> &)
    : line_(line) {}

uint32_t Cursor::row() const { return static_cast<uint32_t>(line_.cursorRow()); }

uint32_t Cursor::col() const { return static_cast<uint32_t>(line_.cursorCol()); }

void Cursor::moveLeft() const {
    if (line_.cursorOffset() > 0) line_.setCursorOffset(utf8::previousCluster(line_.content(), line_.cursorOffset()));
}

void Cursor::moveRight() const {
    if (line_.cursorOffset() < line_.content().size())
        line_.setCursorOffset(utf8::nextCluster(line_.content(), line_.cursorOffset()));
}

void Cursor::moveToHome() const { line_.setCursorOffset(0); }

void Cursor::rebaseToCurrentRow() const { line_.rebaseToCurrentRow(); }

void Cursor::moveToEnd() const { line_.setCursorOffset(line_.content().size()); }

size_t Cursor::previousWordOffset() const {
    const auto text = line_.content();
    size_t pos = line_.cursorOffset();
    while (pos > 0 && !isWordAt(text, utf8::previousCluster(text, pos)))
        pos = utf8::previousCluster(text, pos);
    while (pos > 0 && isWordAt(text, utf8::previousCluster(text, pos)))
        pos = utf8::previousCluster(text, pos);
    return pos;
}

size_t Cursor::nextWordOffset() const {
    const auto text = line_.content();
    size_t pos = line_.cursorOffset();
    while (pos < text.size() && !isWordAt(text, pos))
        pos = utf8::nextCluster(text, pos);
    while (pos < text.size() && isWordAt(text, pos))
        pos = utf8::nextCluster(text, pos);
    return pos;
}

void Cursor::moveWordLeft() const { line_.setCursorOffset(previousWordOffset()); }
void Cursor::moveWordRight() const { line_.setCursorOffset(nextWordOffset()); }

std::string Cursor::removeText(const size_t start, const size_t end) const {
    const auto content = line_.content();
    if (start >= end || end > content.size()) return "";
    const auto removed = content.substr(start, end - start);
    line_.removeRange(line_.prompt().size() + start, end - start);
    line_.setCursorOffset(start, false);
    line_.update();
    return removed;
}

void Cursor::putChar(const char c) const { putText(std::string(1, c)); }

void Cursor::putText(const std::string &text) const {
    line_.insertText(line_.prompt().size() + line_.cursorOffset(), text);
    line_.setCursorOffset(line_.cursorOffset() + text.size(), false);
    line_.update();
}

void Cursor::eatChar() const {
    if (line_.cursorOffset() > 0) {
        const size_t start = utf8::previousCluster(line_.content(), line_.cursorOffset());
        line_.removeRange(line_.prompt().size() + start, line_.cursorOffset() - start);
        line_.setCursorOffset(start, false);
        line_.update();
    }
}

void Cursor::deleteChar() const {
    if (line_.cursorOffset() < line_.content().size()) {
        const size_t end = utf8::nextCluster(line_.content(), line_.cursorOffset());
        line_.removeRange(line_.prompt().size() + line_.cursorOffset(), end - line_.cursorOffset());
        line_.update();
    }
}

}   // namespace skl::cmdly

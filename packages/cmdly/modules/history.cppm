/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module;

export module skl.cmdly:history;

import std.compat;
import :exception;

export namespace skl::cmdly {

class History {
public:
    explicit History(const size_t limit);
    virtual ~History() = default;

    void insert(const std::string &line);
    const std::deque<std::string> &lines();

    [[nodiscard]] size_t length() const;

    void clear();
    [[nodiscard]] size_t find(const std::string &query, const size_t start = 0) const;
    void rewind();

    [[nodiscard]] bool isManipulated() const;

    void setTopLine(const std::string &line);

    const std::string &currentLine();
    const std::string &next();
    const std::string &prev();
    /// Loads the history. A missing file is not an error.
    [[nodiscard]] virtual std::expected<void, IOError> load() = 0;

    /// Saves the history atomically.
    [[nodiscard]] virtual std::expected<void, IOError> save() = 0;

protected:
    size_t _limit;
    int _index;
    std::string _top_line;
    std::deque<std::string> _lines;
}; /* End of class History */

class MemoryHistory : public History {
public:
    explicit MemoryHistory(size_t limit = 128);

    [[nodiscard]] std::expected<void, IOError> load() override;

    [[nodiscard]] std::expected<void, IOError> save() override;
}; /* End of class MemoryHistory */

class FileHistory : public History {
public:
    explicit FileHistory(const std::filesystem::path &file_path, const size_t limit = 128);

    [[nodiscard]] std::expected<void, IOError> load() override;
    [[nodiscard]] std::expected<void, IOError> save() override;

private:
    std::filesystem::path _file_path;
}; /* End of class MemoryHistory */

}   // namespace skl::cmdly

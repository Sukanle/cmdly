/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module;

#include <cerrno>
#include <stdlib.h>
#include <unistd.h>

module skl.cmdly;

namespace skl::cmdly {
History::History(const size_t limit)
    : _limit(limit)
    , _index{-1} {}

void History::insert(const std::string &line) {
    if (_limit == 0 || line.empty()) return;

    if (!_lines.empty() && line == _lines.at(0)) return;

    if (const auto found = std::ranges::find(_lines, line); found != _lines.end()) {
        _lines.erase(found);
        _lines.push_front(line);
        return;
    }

    _lines.push_front(line);
    if (_lines.size() > _limit) _lines.pop_back();
}

const std::deque<std::string> &History::lines() { return _lines; }

size_t History::length() const { return _lines.size(); }

void History::clear() {
    _lines.clear();
    rewind();
    _top_line.clear();
}

size_t History::find(const std::string &query, const size_t start) const {
    for (size_t i = start; i < _lines.size(); ++i)
        if (_lines[i].contains(query)) return i;
    return _lines.size();
}

void History::rewind() { _index = -1; }

bool History::isManipulated() const { return _index > -1; }

void History::setTopLine(const std::string &line) { _top_line = line; }

const std::string &History::currentLine() {
    if (_index == -1) return _top_line;
    return _lines.at(_index);
}

const std::string &History::next() {
    if (_index < (static_cast<int>(_lines.size()) - 1)) _index++;
    return currentLine();
}

const std::string &History::prev() {
    if (_index > -1) _index--;
    return currentLine();
}

MemoryHistory::MemoryHistory(size_t limit)
    : History(limit) {}

std::expected<void, IOError> MemoryHistory::load() { return {}; }

std::expected<void, IOError> MemoryHistory::save() { return {}; }

FileHistory::FileHistory(const std::filesystem::path &file_path, const size_t limit)
    : History(limit)
    , _file_path(file_path) {}

std::expected<void, IOError> FileHistory::load() {
    std::error_code error;
    if (!std::filesystem::exists(_file_path, error)) {
        if (error) return std::unexpected(IOError(error, "could not check history file: " + error.message()));
        return {};   // A new history has no file yet.
    }
    std::ifstream fp(_file_path);
    if (!fp) return std::unexpected(IOError("could not open history file for reading"));

    std::vector<std::string> tmp;
    for (std::string line; std::getline(fp, line);)
        tmp.push_back(line);

    if (!fp.eof()) return std::unexpected(IOError("could not read history file"));

    for (auto &it : std::views::reverse(tmp))
        insert(it);

    return {};
}

std::expected<void, IOError> FileHistory::save() {
    // Create the temporary file in the destination directory so rename is atomic.
    std::string temp_path = _file_path.string() + ".tmp.XXXXXX";
    int fd = mkstemp(temp_path.data());
    if (fd < 0)
        return std::unexpected(
            IOError(std::error_code(errno, std::system_category()), "could not create temporary history file"));

    // Close the descriptor and drop the temporary file before reporting.
    const auto discard = [&](IOError error) -> std::expected<void, IOError> {
        if (fd >= 0) close(fd);

        unlink(temp_path.c_str());
        return std::unexpected(std::move(error));
    };

    const auto write_all = [&](const std::string &data) {
        size_t offset = 0;
        while (offset < data.size()) {
            const auto n = ::write(fd, data.data() + offset, data.size() - offset);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) return false;

            offset += static_cast<size_t>(n);
        }
        return true;
    };

    for (const auto &line : _lines)
        if (!write_all(line) || !write_all("\n"))
            return discard(IOError(std::error_code(errno, std::system_category()), "could not write history file"));

    if (fsync(fd) != 0)
        return discard(IOError(std::error_code(errno, std::system_category()), "could not sync history file"));

    if (close(fd) != 0) {
        fd = -1;
        return discard(IOError(std::error_code(errno, std::system_category()), "could not close history file"));
    }
    fd = -1;

    std::error_code error;
    std::filesystem::rename(temp_path, _file_path, error);
    if (error) return discard(IOError(error, "could not replace history file: " + error.message()));

    return {};
}

}   // namespace skl::cmdly

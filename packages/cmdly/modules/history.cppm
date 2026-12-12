/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module;

#include <cerrno>
#include <cstdlib>
#include <unistd.h>

export module skl.cmdly:history;

import std.compat;
import :exception;

export namespace skl::cmdly {

class History {
public:
    explicit History(const std::size_t limit)
        : limit_(limit)
        , index_{-1} {}

    virtual ~History() = default;

    void insert(const std::string &line) {
        if (limit_ == 0 || line.empty()) return;

        if (!lines_.empty() && line == lines_.at(0)) return;

        if (const auto found = std::ranges::find(lines_, line); found != lines_.end()) {
            lines_.erase(found);
            lines_.push_front(line);
            return;
        }

        lines_.push_front(line);
        if (lines_.size() > limit_) lines_.pop_back();
    }

    const std::deque<std::string> &lines() { return lines_; }

    [[nodiscard]] std::size_t length() const { return lines_.size(); }

    void clear() {
        lines_.clear();
        rewind();
        top_line_.clear();
    }

    [[nodiscard]] std::size_t find(const std::string &query, const std::size_t start = 0) const {
        for (std::size_t i = start; i < lines_.size(); ++i)
            if (lines_[i].contains(query)) return i;
        return lines_.size();
    }

    void rewind() { index_ = -1; }

    [[nodiscard]] bool isManipulated() const { return index_ > -1; }

    void setTopLine(const std::string &line) { top_line_ = line; }

    const std::string &currentLine() {
        if (index_ == -1) return top_line_;
        return lines_.at(index_);
    }

    const std::string &next() {
        if (index_ < (static_cast<int>(lines_.size()) - 1)) index_++;
        return currentLine();
    }

    const std::string &prev() {
        if (index_ > -1) index_--;
        return currentLine();
    }

    /// Loads the history. A missing file is not an error.
    [[nodiscard]] virtual std::expected<void, IOError> load() = 0;

    /// Saves the history atomically.
    [[nodiscard]] virtual std::expected<void, IOError> save() = 0;

protected:
    std::size_t limit_;
    int index_;
    std::string top_line_;
    std::deque<std::string> lines_;
}; /* End of class History */

class MemoryHistory : public History {
public:
    explicit MemoryHistory(std::size_t limit = 128)
        : History(limit) {}

    [[nodiscard]] std::expected<void, IOError> load() override { return {}; }

    [[nodiscard]] std::expected<void, IOError> save() override { return {}; }
}; /* End of class MemoryHistory */

class FileHistory : public History {
public:
    explicit FileHistory(const std::filesystem::path &file_path, const std::size_t limit = 128)
        : History(limit)
        , file_path_(file_path) {}

    [[nodiscard]] std::expected<void, IOError> load() override {
        std::error_code error;
        if (!std::filesystem::exists(file_path_, error)) {
            if (error) {
                return std::unexpected(IOError(error, "could not check history file: " + error.message()));
            }
            return {};   // A new history has no file yet.
        }
        std::ifstream fp(file_path_);
        if (!fp) {
            return std::unexpected(IOError("could not open history file for reading"));
        }

        std::vector<std::string> tmp;
        for (std::string line; std::getline(fp, line);) {
            tmp.push_back(line);
        }

        if (!fp.eof()) {
            return std::unexpected(IOError("could not read history file"));
        }

        for (auto &it : std::views::reverse(tmp)) {
            insert(it);
        }
        return {};
    }

    [[nodiscard]] std::expected<void, IOError> save() override {
        // Create the temporary file in the destination directory so rename is atomic.
        std::string temp_path = file_path_.string() + ".tmp.XXXXXX";
        int fd = ::mkstemp(temp_path.data());
        if (fd < 0) {
            return std::unexpected(
                IOError(std::error_code(errno, std::system_category()), "could not create temporary history file"));
        }

        // Close the descriptor and drop the temporary file before reporting.
        const auto discard = [&](IOError error) -> std::expected<void, IOError> {
            if (fd >= 0) {
                ::close(fd);
            }
            ::unlink(temp_path.c_str());
            return std::unexpected(std::move(error));
        };

        const auto write_all = [&](const std::string &data) {
            std::size_t offset = 0;
            while (offset < data.size()) {
                const auto n = ::write(fd, data.data() + offset, data.size() - offset);
                if (n < 0 && errno == EINTR) {
                    continue;
                }
                if (n <= 0) {
                    return false;
                }
                offset += static_cast<std::size_t>(n);
            }
            return true;
        };

        for (const auto &line : lines_) {
            if (!write_all(line) || !write_all("\n")) {
                return discard(IOError(std::error_code(errno, std::system_category()), "could not write history file"));
            }
        }

        if (::fsync(fd) != 0) {
            return discard(IOError(std::error_code(errno, std::system_category()), "could not sync history file"));
        }

        if (::close(fd) != 0) {
            fd = -1;
            return discard(IOError(std::error_code(errno, std::system_category()), "could not close history file"));
        }
        fd = -1;

        std::error_code error;
        std::filesystem::rename(temp_path, file_path_, error);
        if (error) {
            return discard(IOError(error, "could not replace history file: " + error.message()));
        }
        return {};
    }

private:
    std::filesystem::path file_path_;
}; /* End of class MemoryHistory */

}   // namespace skl::cmdly

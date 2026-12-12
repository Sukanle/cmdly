/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module;

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <cerrno>
#  include <stdlib.h>
#  include <unistd.h>
#endif

module skl.cmdly;

namespace skl::cmdly {

namespace {

#ifdef _WIN32
std::error_code lastError() { return std::error_code(static_cast<int>(::GetLastError()), std::system_category()); }
#endif

/**
 * A temporary file next to the destination, filled and then published with a
 * single replace operation.
 *
 * POSIX uses `mkstemp`, `write`, `fsync` and `rename`; Windows uses
 * `GetTempFileNameW`, `WriteFile`, `FlushFileBuffers` and `MoveFileExW` with
 * `MOVEFILE_REPLACE_EXISTING`. Both create the file exclusively, so a name that
 * another process guessed cannot be pre-created to redirect the write.
 */
class TempFile {
public:
    TempFile() = default;
    ~TempFile() { discard(); }
    TempFile(const TempFile &) = delete;
    TempFile &operator=(const TempFile &) = delete;
    TempFile(TempFile &&other) noexcept { swap(other); }
    TempFile &operator=(TempFile &&other) noexcept {
        swap(other);
        return *this;
    }

    static TempFile create(const std::filesystem::path &target);

    [[nodiscard]] bool valid() const;
    [[nodiscard]] std::error_code error() const { return _error; }

    bool write(std::string_view data);
    bool sync();
    bool publish(const std::filesystem::path &target);
    void discard();

private:
    void swap(TempFile &other) noexcept;

    std::error_code _error;
#ifdef _WIN32
    HANDLE _handle = INVALID_HANDLE_VALUE;
    std::filesystem::path _path;
#else
    int _fd = -1;
    std::string _path;
#endif
};

#ifdef _WIN32
TempFile TempFile::create(const std::filesystem::path &target) {
    TempFile file;

    wchar_t name[MAX_PATH] = {};
    const auto directory = target.parent_path().wstring();
    if (!::GetTempFileNameW(directory.empty() ? L"." : directory.c_str(), L"cmd", 0, name)) {
        file._error = lastError();
        return file;
    }

    file._path = name;
    file._handle = ::CreateFileW(name, GENERIC_WRITE, 0, nullptr, TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file._handle == INVALID_HANDLE_VALUE) {
        file._error = lastError();
        file.discard();
    }
    return file;
}

bool TempFile::valid() const { return _handle != INVALID_HANDLE_VALUE; }

bool TempFile::write(const std::string_view data) {
    size_t offset = 0;
    while (offset < data.size()) {
        DWORD written = 0;
        const auto chunk = static_cast<DWORD>(std::min<size_t>(data.size() - offset, 1U << 20));
        if (!::WriteFile(_handle, data.data() + offset, chunk, &written, nullptr) || written == 0) {
            _error = lastError();
            return false;
        }
        offset += written;
    }
    return true;
}

bool TempFile::sync() {
    if (!::FlushFileBuffers(_handle)) {
        _error = lastError();
        return false;
    }
    return true;
}

bool TempFile::publish(const std::filesystem::path &target) {
    if (!::CloseHandle(_handle)) {
        _handle = INVALID_HANDLE_VALUE;
        _error = lastError();
        discard();
        return false;
    }
    _handle = INVALID_HANDLE_VALUE;

    if (!::MoveFileExW(_path.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        _error = lastError();
        discard();
        return false;
    }
    _path.clear();
    return true;
}

void TempFile::discard() {
    if (_handle != INVALID_HANDLE_VALUE) {
        ::CloseHandle(_handle);
        _handle = INVALID_HANDLE_VALUE;
    }
    if (!_path.empty()) {
        ::DeleteFileW(_path.c_str());
        _path.clear();
    }
}

void TempFile::swap(TempFile &other) noexcept {
    std::swap(_error, other._error);
    std::swap(_handle, other._handle);
    std::swap(_path, other._path);
}
#else
TempFile TempFile::create(const std::filesystem::path &target) {
    TempFile file;
    file._path = target.string() + ".tmp.XXXXXX";

    const int fd = ::mkstemp(file._path.data());
    if (fd < 0) {
        file._error = std::error_code(errno, std::system_category());
        return file;
    }
    file._fd = fd;
    return file;
}

bool TempFile::valid() const { return _fd >= 0; }

bool TempFile::write(const std::string_view data) {
    size_t offset = 0;
    while (offset < data.size()) {
        const auto count = ::write(_fd, data.data() + offset, data.size() - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            _error = std::error_code(errno, std::system_category());
            return false;
        }
        offset += static_cast<size_t>(count);
    }
    return true;
}

bool TempFile::sync() {
    if (::fsync(_fd) != 0) {
        _error = std::error_code(errno, std::system_category());
        return false;
    }
    return true;
}

bool TempFile::publish(const std::filesystem::path &target) {
    if (::close(_fd) != 0) {
        _fd = -1;
        _error = std::error_code(errno, std::system_category());
        discard();
        return false;
    }
    _fd = -1;

    std::error_code error;
    std::filesystem::rename(_path, target, error);
    if (error) {
        _error = error;
        discard();
        return false;
    }
    _path.clear();
    return true;
}

void TempFile::discard() {
    if (_fd >= 0) {
        ::close(_fd);
        _fd = -1;
    }
    if (!_path.empty()) {
        ::unlink(_path.c_str());
        _path.clear();
    }
}

void TempFile::swap(TempFile &other) noexcept {
    std::swap(_error, other._error);
    std::swap(_fd, other._fd);
    std::swap(_path, other._path);
}
#endif

}   // namespace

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
    auto file = TempFile::create(_file_path);
    if (!file.valid()) {
        return std::unexpected(IOError(file.error(), "could not create temporary history file"));
    }

    for (const auto &line : _lines) {
        if (!file.write(line) || !file.write("\n")) {
            return std::unexpected(IOError(file.error(), "could not write history file"));
        }
    }

    if (!file.sync()) {
        return std::unexpected(IOError(file.error(), "could not sync history file"));
    }

    if (!file.publish(_file_path)) {
        return std::unexpected(IOError(file.error(), "could not replace history file"));
    }

    return {};
}

}   // namespace skl::cmdly

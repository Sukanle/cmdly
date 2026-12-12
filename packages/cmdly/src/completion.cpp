/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

module skl.cmdly;

import std.compat;

namespace skl::cmdly {

Completion::SearchResult::SearchResult()
    : smallest_word_length(0)
    , longest_word_length(0) {}

Completion::SearchResult::SearchResult(
    const std::vector<std::string> &words_, size_t longest_word_length_, std::string longest_common_prefix_)
    : words(words_)
    , smallest_word_length(0)
    , longest_word_length(longest_word_length_)
    , longest_common_prefix(std::move(longest_common_prefix_)) {}

size_t Completion::SearchResult::size() const { return words.size(); }

bool Completion::SearchResult::empty() const { return words.empty(); }

Completion::Completion()
    : key_tab_counter_(0)
    , longest_word_length_(0) {}

void Completion::insert(const std::string &word) {
    words_.insert(word);
    if (word.size() > longest_word_length_) longest_word_length_ = word.size();
}

void Completion::insert(const std::initializer_list<std::string> words) {
    for (auto &word : words)
        insert(word);
}

std::shared_ptr<Completion::SearchResult> Completion::search(const std::string &phrase) {
    return searchCandidates(std::vector<std::string>(words_.begin(), words_.end()), phrase);
}

std::shared_ptr<Completion::SearchResult> Completion::searchCandidates(
    std::vector<std::string> candidates, const std::string &phrase) {
    std::ranges::sort(candidates);

    auto result = std::make_shared<SearchResult>();
    result->words = candidates
                  | std::views::filter([&phrase](const std::string &word) { return word.starts_with(phrase); })
                  | std::ranges::to<std::vector<std::string>>();
    if (result->words.empty()) return result;

    const auto lengths = result->words | std::views::transform([](const std::string &word) { return word.size(); });
    result->longest_word_length = std::ranges::max(lengths);
    result->smallest_word_length = std::ranges::min(lengths);

    if (result->size() < 2) return result;

    // The candidates are sorted, so the prefix shared by the first and the last
    // word is the prefix shared by every word in between.
    const auto &first = result->words.front();
    const auto &last = result->words.back();
    const auto common = std::ranges::mismatch(first, last);
    result->longest_common_prefix = first.substr(0, static_cast<std::size_t>(common.in1 - first.begin()));

    return result;
}

Completion::Status Completion::invoke(const Key &key, Line &line, Cursor &cursor, Terminal &terminal) {
    if (key != Key::Tab) {
        key_tab_counter_ = 0;
        return Status::OK;
    }

    const auto content = line.content();
    const auto offset = line.cursorOffset();
    size_t token_start = offset;
    while (token_start > 0 && !isspace(static_cast<unsigned char>(content[token_start - 1])))
        --token_start;

    size_t token_end = offset;
    while (token_end < content.size() && !isspace(static_cast<unsigned char>(content[token_end])))
        ++token_end;

    const auto phrase = content.substr(token_start, offset - token_start);
    const bool argument = token_start != 0;
    if (argument && !argument_handler_) {
        key_tab_counter_ = 0;
        return Status::OK;
    }
    key_tab_counter_++;
    if (key_tab_counter_ == 1 && content.empty()) {
        terminal.bell();
        return Status::OK;
    }

    auto result = argument
                    ? searchCandidates(argument_handler_({content, offset, token_start, token_end, phrase}), phrase)
                    : search(phrase);
    if (result->empty()) {
        key_tab_counter_ = 0;
        return Status::OK;
    }

    std::string replacement;
    bool replace_token = false;
    if (result->size() == 1) {
        replacement = result->words.front();
        if (token_end == content.size()) replacement += ' ';
        replace_token = true;
    } else {
        cursor.moveToEnd();
        showSearchResult(terminal, result);
        cursor.rebaseToCurrentRow();
        if (result->longest_common_prefix.size() > phrase.size()) {
            replacement = result->longest_common_prefix;
            replace_token = true;
        }
    }

    key_tab_counter_ = 0;
    if (replace_token) {
        line.setContent(content.substr(0, token_start) + replacement + content.substr(token_end));
        line.setCursorOffset(token_start + replacement.size(), false);
    } else
        line.setCursorOffset(offset, false);

    line.update();

    return Status::OK;
}

void Completion::showSearchResult(Terminal &terminal, const std::shared_ptr<Completion::SearchResult> &result) {
    if (result->empty()) return;

    size_t line_size = 0;
    auto [cols, rows] = terminal.getSize();

    constexpr size_t align = 2;
    const size_t word_max_length = result->longest_word_length + align;

    std::string text = "\n";
    for (const auto &keyword : result->words) {
        if ((line_size + word_max_length) >= cols) {
            text += '\n';
            line_size = 0;
        }
        line_size += word_max_length;
        std::format_to(std::back_inserter(text), "{:<{}}", keyword, word_max_length);
    }
    text += '\n';

    terminal.writeText(text);
}

} /* End of namespace skl::cmdly */

/*
 * Copyright (c) 2023-2026 by Łukasz Marcin Podkalicki <lpodkalicki@gmail.com>
 * Copyright 2026 Sukanle <496973226@qq.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0
 */

export module skl.cmdly:completion;

import std.compat;
import :listener;

export namespace skl::cmdly {

class Terminal;

class Completion : public KeyPressedListener {
public:
    struct Context {
        std::string line;
        size_t cursor;
        size_t token_start;
        size_t token_end;
        std::string prefix;
    }; /* End of struct Context */

    using ArgumentHandler = std::function<std::vector<std::string>(const Context &)>;

    struct SearchResult {
        std::vector<std::string> words;
        size_t smallest_word_length;
        size_t longest_word_length;
        std::string longest_common_prefix;

        SearchResult();

        explicit SearchResult(
            const std::vector<std::string> &words_, size_t longest_word_length_, std::string longest_common_prefix_);

        [[nodiscard]] size_t size() const;

        [[nodiscard]] bool empty() const;
    }; /* End of struct SearchResult */

    Completion();
    void insert(const std::string &word);
    void insert(std::initializer_list<std::string> words);
    void setArgumentHandler(ArgumentHandler handler) { _argument_handler = std::move(handler); }
    std::shared_ptr<Completion::SearchResult> search(const std::string &phrase);
    void resetTabCounter() { _key_tab_counter = 0; }
    Completion::Status invoke(const Key &key, Line &line, Cursor &, Terminal &terminal) override;

protected:
    std::set<std::string> _words;
    uint16_t _key_tab_counter;
    uint16_t _longest_word_length;
    ArgumentHandler _argument_handler;

    static std::shared_ptr<SearchResult> searchCandidates(
        std::vector<std::string> candidates, const std::string &phrase);

    static void showSearchResult(Terminal &terminal, const std::shared_ptr<Completion::SearchResult> &result);
}; /* End of class Completion */

}   // namespace skl::cmdly

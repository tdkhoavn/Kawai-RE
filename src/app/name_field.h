#pragma once

#include <string>

namespace kawai {

// A one-line text input of limited length, holding UTF-8.
//
// Vietnamese input methods such as UniKey send a word's letters as they are
// typed, then erase and retype its end to add a mark. They cannot tell that a
// letter was refused, and would erase too much. So a few characters beyond the
// limit are kept, unseen, for them to erase.
class NameField {
public:
    static constexpr int kMaxCharacters = 16;

    NameField() = default;
    explicit NameField(const std::string& text) { append(text); }

    // What fits within the limit.
    std::string text() const;
    void append(const std::string& typed);
    void eraseLast();
    // Forget what was typed beyond the limit.
    void finish() { typed_ = text(); }

private:
    static constexpr int kMaxUnseen = 8;  // longer than any Vietnamese syllable

    std::string typed_;
};

}  // namespace kawai

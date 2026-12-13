#pragma once

#include <string>

namespace kawai {

// A one-line text input of limited length, holding UTF-8.
class NameField {
public:
    static constexpr int kMaxCharacters = 8;

    NameField() = default;
    explicit NameField(const std::string& text) { append(text); }

    const std::string& text() const { return text_; }
    // Add typed text, as much as fits.
    void append(const std::string& typed);
    void eraseLast();

private:
    std::string text_;
};

}  // namespace kawai

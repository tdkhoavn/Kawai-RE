#include "app/name_field.h"

namespace kawai {

namespace {

bool isContinuation(char c) { return (static_cast<unsigned char>(c) & 0xC0) == 0x80; }

// The start of `text`, up to `count` characters.
std::string firstCharacters(const std::string& text, int count) {
    std::size_t end = 0;
    while (end < text.size() && (isContinuation(text[end]) || count-- > 0)) ++end;
    return text.substr(0, end);
}

}  // namespace

std::string NameField::text() const { return firstCharacters(typed_, kMaxCharacters); }

void NameField::append(const std::string& typed) {
    for (const char c : typed)
        if (static_cast<unsigned char>(c) >= ' ') typed_ += c;  // no control characters
    typed_ = firstCharacters(typed_, kMaxCharacters + kMaxUnseen);
}

void NameField::eraseLast() {
    while (!typed_.empty() && isContinuation(typed_.back())) typed_.pop_back();
    if (!typed_.empty()) typed_.pop_back();
}

}  // namespace kawai

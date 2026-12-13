#include "app/name_field.h"

#include <algorithm>

namespace kawai {

namespace {

bool isContinuation(char c) { return (static_cast<unsigned char>(c) & 0xC0) == 0x80; }

}  // namespace

void NameField::append(const std::string& typed) {
    auto left = kMaxCharacters - std::count_if(text_.begin(), text_.end(), [](char c) { return !isContinuation(c); });
    for (std::size_t i = 0; i < typed.size();) {
        std::size_t end = i + 1;
        while (end < typed.size() && isContinuation(typed[end])) ++end;
        const bool control = static_cast<unsigned char>(typed[i]) < ' ';
        if (!control && left-- <= 0) return;
        if (!control) text_.append(typed, i, end - i);
        i = end;
    }
}

void NameField::eraseLast() {
    while (!text_.empty() && isContinuation(text_.back())) text_.pop_back();
    if (!text_.empty()) text_.pop_back();
}

}  // namespace kawai

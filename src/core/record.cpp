#include "core/record.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace kawai {

namespace {

constexpr std::size_t kNameBytes = 8, kRowBytes = kNameBytes + sizeof(float);
constexpr int kMaxScore = 9'999'999;

// The Original adds its 1-based position to the code of each character.
std::string decodeName(std::string bytes, bool (*isLeadByte)(unsigned char)) {
    bytes.erase(bytes.find_last_not_of(' ') + 1);
    std::string name;
    int position = 1;
    for (std::size_t i = 0; i < bytes.size(); ++i, ++position) {
        unsigned code = static_cast<unsigned char>(bytes[i]);
        const bool wide = isLeadByte(static_cast<unsigned char>(code)) && i + 1 < bytes.size();
        if (wide) code = code << 8 | static_cast<unsigned char>(bytes[++i]);
        code -= position;
        if (wide) name += static_cast<char>(code >> 8);
        else if (code < ' ' || code > 0xFF) continue;  // not something a player can type
        name += static_cast<char>(code);
    }
    return name;
}

}  // namespace

int Record::insert(const std::string& name, int score) {
    int row = kSize - 1;
    entries_[row] = {name, score};
    // A tie stays below the older result.
    for (; row > 0 && entries_[row].score > entries_[row - 1].score; --row)
        std::swap(entries_[row], entries_[row - 1]);
    return row;
}

std::string formatRecord(const Record& record) {
    std::string text;
    for (const auto& [name, score] : record.entries())
        if (score > 0) text += std::to_string(score) + '\t' + name + '\n';
    return text;
}

Record parseRecord(const std::string& text) {
    Record::Entries entries;
    std::size_t row = 0;
    std::istringstream in(text.rfind("\xEF\xBB\xBF", 0) == 0 ? text.substr(3) : text);
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const std::string score = line.substr(0, line.find('\t'));
        const bool valid = row < entries.size() && score.size() < line.size() && !score.empty() &&
                           score.size() <= 7 && score.find_first_not_of("0123456789") == std::string::npos;
        if (!valid || (row > 0 && std::stoi(score) > entries[row - 1].score))
            throw std::runtime_error("not a valid Record row: " + line);
        entries[row++] = {line.substr(score.size() + 1), std::stoi(score)};
    }
    return Record(std::move(entries));
}

Record parseOriginalRecord(const std::string& data, bool (*isLeadByte)(unsigned char)) {
    if (data.size() != kRowBytes * Record::kSize) throw std::runtime_error("not a d4s.hst file: wrong size");
    Record::Entries entries;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const std::string row = data.substr(i * kRowBytes, kRowBytes);
        static_assert(sizeof(float) == sizeof(std::uint32_t));
        float score;
        std::memcpy(&score, row.data() + kNameBytes, sizeof score);
        // Written so that NaN fails too.
        if (!(score >= 0 && score <= kMaxScore) || (i > 0 && score > entries[i - 1].score))
            throw std::runtime_error("not a d4s.hst file: bad score");
        entries[i].score = static_cast<int>(std::lround(score));
        if (entries[i].score > 0) entries[i].name = decodeName(row.substr(0, kNameBytes), isLeadByte);
    }
    return Record(std::move(entries));
}

}  // namespace kawai

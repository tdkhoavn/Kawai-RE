#pragma once

#include <array>
#include <string>
#include <utility>

namespace kawai {

// The ten best results. Rules: docs/spec/record.md
class Record {
public:
    static constexpr int kSize = 10;

    struct Entry {
        std::string name;  // UTF-8
        int score = 0;     // 0 marks an empty row
    };
    using Entries = std::array<Entry, kSize>;

    Record() = default;
    explicit Record(Entries entries) : entries_(std::move(entries)) {}

    const Entries& entries() const { return entries_; }
    bool qualifies(int score) const { return score > entries_.back().score; }
    // Add a score that qualifies, dropping the last row. Returns its row.
    int insert(const std::string& name, int score);
    void rename(int row, const std::string& name) { entries_.at(row).name = name; }

private:
    Entries entries_;
};

// One `score<tab>name` line per row that is not empty.
// Parsing throws std::runtime_error on anything else.
std::string formatRecord(const Record& record);
Record parseRecord(const std::string& text);

// Read the contents of the Original's d4s.hst. Names stay in the code page
// the file was written in; `isLeadByte` tells which bytes start a two-byte
// character there. Throws std::runtime_error if this is not such a file.
Record parseOriginalRecord(const std::string& data, bool (*isLeadByte)(unsigned char));

}  // namespace kawai

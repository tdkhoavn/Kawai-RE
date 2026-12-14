#include <doctest/doctest.h>

#include <cstring>
#include <stdexcept>

#include "app/name_field.h"
#include "core/record.h"

using namespace kawai;

namespace {

bool noLeadByte(unsigned char) { return false; }
bool big5LeadByte(unsigned char c) { return c >= 0x81 && c <= 0xFE; }

// One row as the Original writes it; `name` is already shifted.
std::string row(std::string name, float score) {
    name.resize(8, ' ');
    char bytes[sizeof score];
    std::memcpy(bytes, &score, sizeof score);
    return name + std::string(bytes, sizeof score);
}

std::string originalFile(const std::string& first) {
    std::string data = first;
    while (data.size() < 120) data += row("", 0);
    return data;
}

}  // namespace

TEST_CASE("a score must beat row 10 of the Record") {
    Record record;
    CHECK_FALSE(record.qualifies(0));
    for (int i = 0; i < Record::kSize; ++i) record.insert("p", 100);
    CHECK_FALSE(record.qualifies(100));
    CHECK(record.qualifies(101));
}

TEST_CASE("a new result goes below the ones it ties with") {
    Record record;
    CHECK(record.insert("a", 100) == 0);
    CHECK(record.insert("b", 300) == 0);
    CHECK(record.insert("c", 100) == 2);
    CHECK(record.insert("d", 200) == 1);
    record.rename(1, "D");
    CHECK(formatRecord(record) == "300\tb\n200\tD\n100\ta\n100\tc\n");
}

TEST_CASE("row 10 drops out of a full Record") {
    Record record;
    for (int i = 1; i <= Record::kSize; ++i) record.insert("p", i * 10);
    CHECK(record.insert("new", 15) == 9);
    CHECK(record.entries().back().name == "new");
    CHECK(record.entries()[8].score == 20);
}

TEST_CASE("the Record survives being saved and loaded") {
    Record record;
    record.insert("Tí  nị", 5000);
    record.insert("", 20);
    const std::string text = formatRecord(record);
    CHECK(formatRecord(parseRecord(text)) == text);
    CHECK(parseRecord(text).entries()[0].name == "Tí  nị");
    CHECK(formatRecord(parseRecord("")) == "");
    CHECK(parseRecord("50\tAn\r\n").entries()[0].name == "An");
}

TEST_CASE("a damaged Record is reported") {
    for (const char* text : {"abc", "12", "x\ty", "-5\ta", "10\ta\n20\tb", "99999999\ta"})
        CHECK_THROWS_AS(parseRecord(text), std::runtime_error);
    std::string tooLong;
    for (int i = 0; i <= Record::kSize; ++i) tooLong += "5\ta\n";
    CHECK_THROWS_AS(parseRecord(tooLong), std::runtime_error);
}

TEST_CASE("the file of the Original is read") {
    // "Player" and "An B", each character shifted by its position
    const auto record = parseOriginalRecord(
        originalFile(row("Qnd}jx", 4321) + row("Bp#F", 20)), noLeadByte);
    CHECK(formatRecord(record) == "4321\tPlayer\n20\tAn B\n");
    CHECK(formatRecord(parseOriginalRecord(originalFile(""), noLeadByte)) == "");
}

TEST_CASE("a two-byte character of the Original counts as one") {
    // A4 A4 and A4 E5 in Big5, then "A"
    const auto record = parseOriginalRecord(originalFile(row("\xA4\xA5\xA4\xE7" "D", 60)), big5LeadByte);
    CHECK(record.entries()[0].name == "\xA4\xA4\xA4\xE5" "A");
}

TEST_CASE("other files are not taken for the Original's") {
    CHECK_THROWS_AS(parseOriginalRecord("", noLeadByte), std::runtime_error);
    CHECK_THROWS_AS(parseOriginalRecord(std::string(120, '\xFF'), noLeadByte), std::runtime_error);
    CHECK_THROWS_AS(parseOriginalRecord(originalFile(row("", -1)), noLeadByte), std::runtime_error);
}

TEST_CASE("a name is limited in characters, not bytes") {
    NameField field("Nguyễn Thị");
    field.append("\tÁnh Tuyết");
    CHECK(field.text() == "Nguyễn ThịÁnh Tu");
    field.finish();
    for (int i = 0; i < 12; ++i) field.eraseLast();
    CHECK(field.text() == "Nguy");
    for (int i = 0; i < 9; ++i) field.eraseLast();
    CHECK(field.text().empty());
}

TEST_CASE("an input method can add a mark at the limit of a name") {
    // What UniKey sends for "Traanf": letters, then erasing and retyping.
    const auto type = [](NameField& field) {
        for (const char* letter : {"T", "r", "a"}) field.append(letter);
        field.eraseLast();
        field.append("â");
        field.append("n");
        field.eraseLast();
        field.eraseLast();
        field.append("ần");
    };
    NameField name("Khoa ");
    type(name);
    CHECK(name.text() == "Khoa Trần");

    const std::string full = "0123456789abcdefTrần";
    for (int before = 11; before <= 16; ++before) {
        CAPTURE(before);
        NameField field(full.substr(0, before));
        type(field);
        CHECK(field.text() == NameField(full.substr(0, before) + "Trần").text());
    }
}

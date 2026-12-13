#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>

#include "core/board.h"

using namespace kawai;

TEST_CASE("Rnd yields VB's well-known first numbers") {
    VbRandom random;
    // .7055475, .533424, .5795186 times 256, rounded down
    CHECK(random.below(256) == 180);
    CHECK(random.below(256) == 136);
    CHECK(random.below(256) == 148);
}

TEST_CASE("Randomize keeps the low byte and mixes the argument's high word") {
    VbRandom random(0x50042);
    random.randomize(1.0);  // high word 0x3FF00000
    CHECK(random.state() == 0x3ff042);
}

TEST_CASE("deal gives 36 kinds of 4 Tiles inside an empty border") {
    Board board;
    board.deal();
    int kinds[36] = {}, sprites[42] = {};
    for (int y = 0; y < Board::kRows; ++y)
        for (int x = 0; x < Board::kColumns; ++x) {
            const auto& tile = board.at({x, y});
            const bool border = x == 0 || x == 17 || y == 0 || y == 10;
            CHECK(tile.has_value() != border);
            if (tile) ++kinds[tile->kind], ++sprites[tile->sprite];
        }
    for (int n : kinds) CHECK(n == 4);
    for (int i = 0; i < 42; ++i) CHECK(sprites[i] == (i < 34 ? 4 : 1));
}

namespace {

Board readBoard(std::istream& in) {
    Board board;
    std::string word;
    for (int i = 0; i < Board::kColumns * Board::kRows; ++i) {
        REQUIRE(static_cast<bool>(in >> word));
        if (word != ".")
            board.set({i % Board::kColumns, i / Board::kColumns}, Tile{0, std::stoi(word)});
    }
    return board;
}

bool sameKinds(const Board& a, const Board& b) {
    for (int y = 0; y < Board::kRows; ++y)
        for (int x = 0; x < Board::kColumns; ++x) {
            const auto &p = a.at({x, y}), &q = b.at({x, y});
            if (p.has_value() != q.has_value() || (p && p->kind != q->kind)) return false;
        }
    return true;
}

}  // namespace

// Answers produced by the Original's own code: python -m kawai_tools golden
TEST_CASE("Board behaves like the Original") {
    std::ifstream file(KAWAI_TEST_DATA "/original_board.txt");
    REQUIRE(file.is_open());
    Board board;
    int stage = 0, links = 0, boards = 0;
    for (std::string line; std::getline(file, line);) {
        INFO(line);
        std::istringstream in(line);
        std::string command;
        in >> command;
        if (command == "board") {
            in >> stage;
            board = readBoard(in);
            ++boards;
        } else if (command == "move") {
            int expected;
            in >> expected;
            CHECK(board.findMove().has_value() == (expected == 1));
        } else if (command == "link") {
            Point a, b;
            in >> a.x >> a.y >> b.x >> b.y;
            Link expected;
            for (Point p; in >> p.x >> p.y;) expected.push_back(p);
            CHECK(board.findLink(a, b).value_or(Link{}) == expected);
            ++links;
        } else if (command == "shuffle") {
            std::uint32_t before, after;
            in >> before >> after;
            VbRandom random(before);
            Board shuffled = board;
            shuffled.shuffle(random);
            CHECK(sameKinds(shuffled, readBoard(in)));
            CHECK(random.state() == after);
        } else if (command == "shift") {
            Board shifted = board;
            shifted.shift(stage);
            CHECK(sameKinds(shifted, readBoard(in)));
        } else {
            FAIL("unknown command");
        }
    }
    CHECK(boards == 140);
    CHECK(links > 8000);
}

#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>

#include "core/board.h"

using namespace kawai;

namespace {
const int kColumns = Board().columns(), kRows = Board().rows();
}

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
    VbRandom random(7);
    Board board;
    board.deal(random);
    CHECK(random.state() == 7);  // the Original draws no numbers here
    int kinds[36] = {}, sprites[42] = {};
    for (int y = 0; y < kRows; ++y)
        for (int x = 0; x < kColumns; ++x) {
            const auto& tile = board.at({x, y});
            const bool border = x == 0 || x == 17 || y == 0 || y == 10;
            CHECK(tile.has_value() != border);
            if (tile) ++kinds[tile->kind], ++sprites[tile->sprite];
        }
    for (int n : kinds) CHECK(n == 4);
    for (int i = 0; i < 42; ++i) CHECK(sprites[i] == (i < 34 ? 4 : 1));
}

TEST_CASE("a phone's Board gets 21 kinds of 4 Tiles, not always the same") {
    VbRandom random;
    int dealt[kSpriteCount] = {};
    for (int deal = 0; deal < 100; ++deal) {
        Board board(kPhoneRules.board);
        board.deal(random);
        int kinds[kKindCount] = {}, sprites[kSpriteCount] = {};
        for (int y = 0; y < 9; ++y)
            for (int x = 0; x < 14; ++x) {
                const auto& tile = board.at({x, y});
                const bool border = x == 0 || x == 13 || y == 0 || y == 8;
                REQUIRE(tile.has_value() != border);
                if (!tile) continue;
                REQUIRE(tile->kind == kindOf(tile->sprite));
                ++kinds[tile->kind], ++sprites[tile->sprite], ++dealt[tile->sprite];
            }
        int used = 0;
        for (int n : kinds) {
            CHECK((n == 0 || n == 4));
            used += n == 4;
        }
        CHECK(used == 21);
        for (int i = 34; i < kSpriteCount; ++i) CHECK(sprites[i] <= 1);
    }
    for (int n : dealt) CHECK(n > 0);
}

TEST_CASE("a phone's Board shifts in halves of 6 columns") {
    const auto row = [](int stage) {
        Board board(kPhoneRules.board);
        for (const int x : {3, 6, 7, 10}) board.set({x, 7}, Tile{x, x});
        board.shift(stage);
        std::string result;
        for (int x = 0; x < board.columns(); ++x) {
            const auto& tile = board.at({x, 7});
            result += tile ? static_cast<char>('a' + tile->kind) : '.';
        }
        return result;
    };
    CHECK(row(3) == ".dghk.........");
    CHECK(row(4) == ".........dghk.");
    CHECK(row(5) == ".dg........hk.");
    CHECK(row(6) == ".....dghk.....");
}

TEST_CASE("a Link on a phone's Board may pass through its whole border") {
    Board board(kPhoneRules.board);
    VbRandom random;
    board.deal(random);
    CHECK(board.findLink({1, 7}, {12, 7}) == Link{{1, 7}, {1, 8}, {12, 8}, {12, 7}});
    CHECK(board.findLink({12, 1}, {12, 7}) == Link{{12, 1}, {13, 1}, {13, 7}, {12, 7}});
}

namespace {

Board readBoard(std::istream& in) {
    Board board;
    std::string word;
    for (int i = 0; i < kColumns * kRows; ++i) {
        REQUIRE(static_cast<bool>(in >> word));
        if (word != ".")
            board.set({i % kColumns, i / kColumns}, Tile{0, std::stoi(word)});
    }
    return board;
}

bool sameKinds(const Board& a, const Board& b) {
    for (int y = 0; y < kRows; ++y)
        for (int x = 0; x < kColumns; ++x) {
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

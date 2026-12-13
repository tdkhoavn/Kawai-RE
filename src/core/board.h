#pragma once

#include <array>
#include <optional>
#include <utility>
#include <vector>

#include "core/vb_random.h"

namespace kawai {

struct Point {
    int x = 0;
    int y = 0;
    friend bool operator==(Point a, Point b) { return a.x == b.x && a.y == b.y; }
    friend bool operator!=(Point a, Point b) { return !(a == b); }
};

struct Tile {
    int sprite = 0;
    int kind = 0;  // Tiles match by kind, not by sprite
};

// Corner points of a Link, 2 to 4 of them, starting and ending on a Tile.
using Link = std::vector<Point>;

// The grid of cells, including the empty border a Link may pass through.
// Rules: docs/spec/gameplay.md
class Board {
public:
    static constexpr int kColumns = 18;
    static constexpr int kRows = 11;
    static constexpr int kTileCount = 144;
    static constexpr int kStageCount = 7;

    const std::optional<Tile>& at(Point p) const { return cells_[index(p)]; }
    void set(Point p, std::optional<Tile> tile) { cells_[index(p)] = tile; }
    static bool contains(Point p) {
        return p.x >= 0 && p.x < kColumns && p.y >= 0 && p.y < kRows;
    }

    // Lay out all Tiles in order, unshuffled.
    void deal();
    // Permute the remaining Tiles among the cells they occupy.
    void shuffle(VbRandom& random);
    // Move Tiles the way `stage` (0-based) does after a Pair is removed.
    void shift(int stage);

    // The Link the Original would pick, ignoring whether the kinds match.
    std::optional<Link> findLink(Point a, Point b) const;
    // The first matching pair that has a Link.
    std::optional<std::pair<Point, Point>> findMove() const;

private:
    static constexpr int index(Point p) { return p.y * kColumns + p.x; }
    bool isClear(const Link& link) const;
    void compact(Point first, Point step, int length);

    std::array<std::optional<Tile>, kColumns * kRows> cells_{};
};

}  // namespace kawai
